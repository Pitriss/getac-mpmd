# ACPI Investigation

## Scope
Static endpoint posture classification only. No movement tracking, hinge-path classification or display orientation input.

## OS identification
DSDT `_SB._INI` initializes `OSYS = 0x07D0`, then performs independent `_OSI` checks:
- Linux: 0x03E8
- Windows 2001: 0x07D1
- Windows 2001 SP1: 0x07D1
- Windows 2001 SP2: 0x07D2
- Windows 2001.1: 0x07D3
- Windows 2006: 0x07D6
- Windows 2009: 0x07D9
- Windows 2012: 0x07DC
- Windows 2013: 0x07DD
- Windows 2015: 0x07DF

These are independent `If` statements. Later successful matches overwrite earlier values. The final OSYS value is not yet established.

Observed kernel command line has no explicit `acpi_osi` override. Kernel log reports:
`ACPI: [Firmware Bug]: BIOS _OSI(Linux) query ignored`

## HIDD / INT33D5
DSDT device `HIDD`, HID `INT33D5`, reports present only when `OSYS >= 0x07DC`.
Runtime creates `INT33D5:00`, but logs:
`intel-hid INT33D5:00: failed to enable HID power button`

This is an Intel HID event device, not the Intel HID Sensor Hub. Its initialization failure is separate from sensor enumeration.

## Sensor hubs
Kernel successfully enumerates multiple Intel HID sensor hubs, including:
- 001F:8087:0AC2.0002
- 001F:8087:8AC2.0003
- 001F:8087:0AC2.0004
- 001F:8087:8AC2.0005
- 001F:8087:0AC2.0006
- 001F:8087:8AC2.0007
- 001F:8087:0AC4.0008
- 001F:8087:8AC4.0009

The previously inventoried accelerometer, inclination and rotation IIO devices are not absent because all sensor hubs failed to enumerate.

## EC availability and lid state
DSDT declares `REC = Zero`. The EC `_REG` method sets `REC = One` when the EmbeddedControl operation region becomes available (`Arg0 == 0x03`, `Arg1 == One`). REC is an operation-region availability flag, not a posture flag.

The EC operation region starts at offset zero. Its first fields include:
`MODE, 1`; `FAN, 1`; `LSTE, 1`; `LSW0, 1`.

LSTE is bit 2 of the EC RAM region.

`LID0._LID` initializes its result to one. If REC is set, it returns `LSTE ^ One`. Therefore before EC availability it reports open; after availability it returns the inverse of the EC LSTE bit.

## LSEN
LSEN is a separate one-bit EC field, not REC or LSTE.

Observed uses:
- `MPMD.G008` reads LSEN.
- `MPMD.S009` writes LSEN.
- `MPMD.G003` consults LSEN during brightness-table lookup.
- EC queries `_Q25` and `_Q26` inspect it during brightness handling.
- `_Q3C` may clear it before calling `MPMD.S007`.
- `_Q56` and `_Q57` update it.

Its exact hardware meaning remains unresolved. Current evidence suggests a firmware-controlled display/event handling state. There is no evidence that it enables accelerometers or controls posture classification.

## NBTL tablet-mode flag

The DSDT declares `NBTL` in the EC field at offset `0x1D`. Its position is
bit 6 of EC register `0x20` (mask `0x40`).

`MPMD.G012` reads `EC0.NBTL` and combines it with `EC0.DEGS` in the returned
value:

    Local0 = ^^EC0.DEGS
    Local0 |= (^^EC0.NBTL << 0x08)

No AML callers of `MPMD.G012` were found.

Direct EC reads using the read-only `ec_sys` debug interface produced:

| Physical position | EC[0x20] | NBTL |
|---|---:|---:|
| Ordinary laptop | `0x80` | 0 |
| Display open 180 degrees | `0x80` | 0 |
| Folded-flat tablet | `0xC0` | 1 |

The same values were confirmed on the default boot configuration, without
an ACPI OSI override.

The DKMS driver now reads EC register `0x20` through the kernel `ec_read()`
API and exposes bit `0x40` as a read-only `tablet_mode` sysfs attribute.
The userspace classifier discovers that attribute by enumerating ACPI device
directories; it does not depend on a hardcoded ACPI instance name.

The ACPI lid switch reports open in both ordinary laptop and folded-flat
tablet positions. A closed lid is classified separately as `CLOSED_LAPTOP`;
with the lid open, `NBTL` distinguishes `LAPTOP` from `TABLET`.

Hardware verification on the Getac V110G3 confirmed `tablet_mode=0` in
ordinary laptop position and `tablet_mode=1` in the folded-flat tablet
position. This is the signal used for static posture classification.
It is independent of `LSEN`; there is no evidence that `LSEN` participates
in tablet-mode detection.

## MPMD.G003 brightness error
`MPMD.G003` reads EC0.BACL and searches BCLL. For `OSYS >= 0x07DC`, it uses index `0x36`; otherwise it uses `0x14`.

Observed kernel error:
`Index (0x36) beyond package end (0x15)`, followed by failure in `MPMD.G003` and `DD1F._BQC`.

A package with 0x15 entries has valid indices 0 through 0x14. The newer branch's upper index is therefore inconsistent with that package. This explains the brightness query error, not the posture sensor issue.

## Current conclusions
1. REC tracks EC operation-region availability.
2. LSTE is the EC bit used by LID0._LID after REC becomes true.
3. LSEN is independent; its exact meaning is unresolved.
4. INT33D5 is present at runtime, but Intel HID power-button initialization fails.
5. Intel HID sensor hubs enumerate successfully.
6. The brightness query has an OSYS-dependent package-index error.
7. Effective OSYS has not yet been directly established.
8. No ACPI override or firmware modification has been applied.

## Next investigation
- Establish effective OSYS and accepted Windows `_OSI` strings.
- Trace `_Q56` and `_Q57` to identify what changes LSEN.
- Investigate INT33D5 power-button initialization separately.
- Do not infer LSEN controls the sensor hub without direct evidence.
