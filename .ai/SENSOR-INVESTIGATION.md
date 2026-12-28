# Getac V110G3 sensor investigation

## Scope

The classifier recognizes only the final physical endpoint:
- ACPI lid closed: CLOSED_LAPTOP
- Lid open and device folded flat: TABLET
- Lid open in any other position: LAPTOP
- Unknown or invalid state: UNAVAILABLE

Do not use movement, hinge trajectory, intermediate positions, screen rotation, or display orientation as classifier inputs.

## Sensor hub topology

Two Intel HID sensor hubs are present.

Hub A: 001F:8087:0AC2.0004
- IIO device 0: dev_rotation, HID 20008a.26
- IIO device 5: accel_3d, HID 200020
- IIO device 6: incli_3d, HID 200086.27
- IIO device 9: accel_3d, HID 200021

Hub B: 001F:8087:8AC2.0005
- IIO device 2: dev_rotation, HID 20008a.35
- IIO device 10: incli_3d, HID 200086.36
- IIO device 12: accel_3d, HID 200029
- IIO device 13: accel_3d, HID 200030

The two hubs are distinct. Their physical mounting roles have not been established.

## Accelerometer measurements

Three physical positions were measured.

Ordinary laptop:
- HID .29: (0.206956, -8.966185, -4.291174) m/s2
- HID .20: (0.222410, -8.945504, -4.357630)
- HID .30: (-0.128802, 0.167222, 9.478715)
- HID .21: (-0.280667, 0.161103, 9.474322)

Laptop with lid inclined to 180 degrees:
- HID .29: (0.253112, 0.210515, -10.009553)
- HID .20: (0.235452, 0.213104, -9.570038)
- HID .30: (-0.128635, 0.014238, 9.474322)
- HID .21: (-0.128635, 0.011179, 9.478715)

Folded-flat tablet:
- HID .29: (-0.178989, -0.171919, -9.953247)
- HID .20: (-0.189226, -0.138824, -9.959964)
- HID .30: (-0.279128, 0.014238, 9.330713)
- HID .21: (-0.279128, 0.013287, 9.464555)

HID .20 and .29 produce nearly identical readings. HID .21 and .30 also produce nearly identical readings. These are not proven physical sensor pairs.

A separate 20-sample dataset showed approximately 63.4 degrees separation between tablet and ordinary laptop for .20 and .29, with less than 0.6 degrees maximum within-class deviation. Sensors .21 and .30 changed by less than 1 degree between those two tested positions.

## Failed classifier experiment

Using only gravity direction from .20 and .29:
- Folded-flat tablet was classified as TABLET.
- Ordinary laptop was classified as LAPTOP.
- Laptop with lid at 180 degrees was incorrectly classified as TABLET.

Therefore gravity direction from these accelerometers alone is insufficient. Do not commit or deploy that classifier.

## IIO buffered sensor metadata

IIO device 0 and 2:
- Channel: in_rot_quaternion
- Scan index 0, timestamp index 1
- Format: le:s16/32X4>>0
- Scale: 0.000100000
- Sampling frequency: 10 Hz
- Buffer scan size: 24 bytes

IIO device 6 and 10:
- Channels: in_incli_x, in_incli_y, in_incli_z
- Scan indices 0, 1, 2; timestamp index 3
- Each inclination channel: le:s32/32>>0
- Scale: 0.000000174 radians per raw unit
- Sampling frequency: 10 Hz
- Buffer scan size: 24 bytes, including alignment padding before timestamp

Device nodes exist at /dev/iio:device0, 2, 6, and 10. They require root access in the observed configuration.

## Inclination sample captured so far

One capture session produced these approximate decoded values:
- Device 6: (0.00028, -0.02247, 5.52585) radians
- Device 6: (0.00027, -0.02247, 5.52500) radians
- Device 10: (0.00052, -0.02256, 5.52163) radians
- Device 10: (0.00023, -0.02264, 5.52021) radians

The physical posture during this capture was not recorded. These values cannot yet be assigned to a posture class.

## Quaternion capture status

The first attempt to read devices 0 and 2 returned no samples. A later diagnostic showed their scale and sampling frequency but still no buffer data. The cause is unresolved. The earlier command suppressed errors, so it did not establish whether buffer activation failed.

## Current conclusions and next investigation

- Do not use the failed gravity-only classifier.
- Do not change the kernel button driver or keyboard/touchpad behavior.
- Do not use dev_rotation as a screen-rotation classifier input.
- Inclination devices 6 and 10 are available through IIO buffers and are a candidate source of additional posture information.
- Quaternion devices 0 and 2 need a separate buffer-read investigation.
- Record the physical posture beside every future measurement.
- Preserve raw samples as well as decoded values, device metadata, and the exact capture procedure.

## Inclination capture: three physical positions

Capture procedure: .ai/capture-inclination.py
Raw output: .ai/INCLINATION-MEASUREMENTS.txt
Date: 2026-12-28

One complete 12-byte sample was received per device and position, despite requesting four samples.

Decoded values, radians:

| Position | X | Y | Z |
|---|---:|---:|---:|
| Ordinary laptop | -0.4374798 | -0.9241617 | 4.3671293 |
| Lid open 180 degrees | -0.0744901 | 0.0317240 | 6.1334751 |
| Folded-flat tablet | -0.0793222 | 0.0342209 | 6.1314376 |

Angular separation between normalized vectors:
- Ordinary laptop vs 180-degree: 13.1688 degrees
- Ordinary laptop vs tablet: 13.1735 degrees
- 180-degree vs tablet: 0.0511 degrees

IIO devices 6 and 10 returned exactly identical raw readings in all three captures. They have not demonstrated independent posture information.

Conclusion:
- Inclination readings distinguish ordinary laptop from the two tested flat configurations.
- They do not distinguish the 180-degree lid-open configuration from folded-flat tablet mode.
- Do not use these readings alone as the tablet classifier.
- The capture produced only one sample per device and posture. Treat results as preliminary.
- Preserve this dataset; do not repeat these measurements without a specific reason.
