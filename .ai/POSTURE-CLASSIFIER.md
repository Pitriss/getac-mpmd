# MPMD posture classifier: implementation notes

## Scope

Detect only the final physical position that constitutes tablet mode.
Do not track movement, folding sequence, hinge path, intermediate postures,
screen rotation, or display orientation.

## Classification truth table

- ACPI lid closed: CLOSED_LAPTOP, regardless of sensor readings.
- ACPI lid open + folded flat, lid inclination 0 degrees: TABLET.
- ACPI lid open + any other physical position: LAPTOP.
- Unknown lid state or unavailable/inconsistent required sensor readings: UNAVAILABLE.

The ACPI lid switch remains independent of tablet posture.

## Sensor evidence

Use HID accelerometers:
- HID-SENSOR-200073.20.auto
- HID-SENSOR-200073.29.auto

The 20-sample tablet/laptop datasets show approximately 63.4 degrees
of mean direction separation for each sensor, with less than 0.6 degrees
maximum within-class deviation in the supplied samples.

HID .21 and .30 show negligible separation and must not influence
the tablet classifier.

Do not assume or describe the physical mounting role of either sensor.

## Classifier design

- Calibrate each required sensor independently in the folded-flat tablet position.
- Store a normalized reference vector for each sensor.
- Compare each live normalized vector with its own calibrated reference.
- Require both sensors to match the tablet reference within tolerance.
- A starting tolerance of 10 degrees is reasonable from the supplied data,
  but must be validated on the actual device.
- Missing, invalid, or mutually inconsistent required readings yield UNAVAILABLE.
- With valid readings outside the tablet tolerance, classify as LAPTOP.
- Use consecutive confirmations or suitable stability filtering to reject
  transient readings. Do not infer or track transitions.

Do not claim that all possible non-tablet positions have been independently
validated. The supplied datasets cover only the two labeled positions.

## ACPI priority

Read /proc/acpi/button/lid/LID0/state.
Closed takes priority over sensor state.
Unknown lid state yields UNAVAILABLE.

## Architecture

Two packages:
1. getac-mpmd: C++ userspace sensor reader, calibration, static posture
   detection, ACPI lid state, daemon/service and status interface.
2. getac-mpmd-tde: TDE Control Center integration and per-user preferences.

No TDE dependency in the core package.

## Explicit exclusions

- Do not modify the existing kernel button driver or its DKMS repository.
- Do not change P1/P2 event handling or key mappings.
- Do not disable the physical keyboard or touchpad in tablet mode.
- Do not use screen rotation as a classifier input.
