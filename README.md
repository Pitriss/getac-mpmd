# getac-mpmd

Native C++17 userspace component for static laptop/tablet posture
classification on Getac hardware.

## Build and test

```sh
sudo apt-get install build-essential cmake
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Posture detection

The classifier uses two independent hardware signals:

- ACPI lid state from `/proc/acpi/button/lid/LID0/state`.
- The kernel driver `tablet_mode` sysfs attribute.

The attribute is discovered by enumerating devices under
`/sys/bus/acpi/devices`; no ACPI instance name is hardcoded. Exactly one
matching attribute must exist and contain a single `0` or `1`. Missing,
unreadable, malformed or ambiguous results are treated as unknown.

The kernel driver reads EC register `0x20`, bit `0x40` (`NBTL` in the DSDT).

Verified on Getac V110G3:

| Physical position | Lid | `tablet_mode` | Result |
|---|---|---:|---|
| Ordinary laptop | Open | 0 | `LAPTOP` |
| Folded-flat tablet | Open | 1 | `TABLET` |

Classification uses only the final physical position. No movement, folding
sequence, hinge-angle tracking or display orientation is used.

| Lid state | Tablet flag | Result |
|---|---|---|
| Closed | Any | `CLOSED_LAPTOP` |
| Open | 0 | `LAPTOP` |
| Open | 1 | `TABLET` |
| Unknown | Any | `UNAVAILABLE` |
| Open | Unknown | `UNAVAILABLE` |

A closed lid takes priority over the tablet flag.

## Sensor diagnostics

IIO sensor discovery and reading remain available as diagnostics.
Accelerometer data is not used by the posture classifier.

## Project boundaries

- No TDE integration is included in this package.
- Desktop integration belongs in `getac-mpmd-tde`.
- Kernel EC access and hardware support belong in `getac-mpmd-dkms`.
- Existing P1/P2 button handling remains unchanged.
- The physical keyboard and touchpad must remain enabled in every posture.
