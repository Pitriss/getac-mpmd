# Screen rotation

## Scope

Screen orientation is separate from static laptop/tablet posture detection.

- The existing posture classifier remains unchanged.
- Sensor-driven rotation is permitted only when posture is TABLET.
- LAPTOP, CLOSED_LAPTOP and UNAVAILABLE disable sensor-driven rotation.
- Manual display rotation remains available in every posture.

## Sensor investigation

### Quaternion devices (investigated, not used for live rotation)

The Getac V110G3 exposes two IIO devices named `dev_rotation`.
Their device numbers must not be hardcoded.

Both devices use HID Sensor Device Orientation and expose a
four-component quaternion. Their HID report descriptors were verified
byte-for-byte identical.

Although the quaternion channels and buffers were enabled and sampled,
both devices repeatedly returned the same frozen values regardless of
physical screen orientation. They are therefore unsuitable as the
live rotation source on this machine.

The historical quaternion captures are retained in
`.ai/QUATERNION-MEASUREMENTS.txt`. The quaternion classification code
and tests remain in the project, but the production rotation daemon
does not use this sensor path.

### Live accelerometer source

The working rotation source is the IIO accelerometer identified by
`HID-SENSOR-200073.20.auto`. The existing `read_accelerometers()`
implementation in `src/iio_reader.cpp` reads its raw X/Y/Z values.
The IIO reader itself was not modified for daemon integration.

Calibration was performed in TABLET mode:

| Screen orientation | Raw X | Raw Y |
|---|---:|---:|
| Landscape | -11908 | -847039 |
| Portrait | 879439 | -62577 |
| Inverted landscape | 18780 | 930934 |
| Inverted portrait | -878892 | -169371 |

Classification uses the dominant absolute X/Y axis:
- Dominant X positive: portrait.
- Dominant X negative: inverted portrait.
- Dominant Y negative: landscape.
- Dominant Y positive: inverted landscape.

Readings where both absolute X and Y are below 100000 raw units
are rejected. The resulting candidate is passed to the existing
rotation filter. The second accelerometer was measured but is not
used for this calibrated mapping.

## Current implementation

- `include/mpmd/screen_rotation.hpp`
- `src/screen_rotation.cpp`
- `tests/test_screen_rotation.cpp`

The screen rotation calculation projects world-up into device
coordinates and classifies the resulting angle into four display
quadrants. Invalid quaternions and unsuitable projections are rejected.

Rotation policy is separate:

- `include/mpmd/rotation_policy.hpp`
- `src/rotation_policy.cpp`
- `tests/test_rotation_policy.cpp`

Modes:
- `automatic`: follow orientation while posture is TABLET.
- `manual`: no sensor-driven rotation.
- `hold_to_rotate`: follow orientation only while the modifier key
  is held, and freeze the current orientation when released.

Manual display selection is outside this policy and remains available
regardless of posture.

## Runtime control state

Implemented:
- `include/mpmd/rotation_control_state.hpp`
- `src/rotation_control_state.cpp`
- `tests/test_rotation_control_state.cpp`

`RotationControlState` stores the selected rotation mode and the
momentary modifier-key state. Automatic rotation remains permitted
only in TABLET posture. In `hold_to_rotate` mode, releasing the
modifier disables further automatic orientation updates without
discarding the last confirmed orientation.

## Production implementation

Production implementation is C/C++ only. Python is limited to
development and testing and is not a production dependency.

The `mpmd-rotationd` daemon currently owns:
- Live accelerometer monitoring.
- TABLET-only automatic rotation gating.
- Rotation candidate filtering and confirmation.
- Runtime rotation mode and modifier state.
- Applying confirmed automatic rotation to the display.

The daemon communicates through the Unix domain socket
`$XDG_RUNTIME_DIR/getac-mpmd.sock`. Its `STATUS` command reports
posture, mode, modifier state, automatic permission and confirmed
orientation. Mode and modifier control commands are also implemented.

Display application currently uses `xrandr` for output `eDP-1`.
The child process explicitly sets `DISPLAY=:0`, because development
may take place through SSH X11 forwarding (`DISPLAY=localhost:10.0`)
while the physical panel belongs to the machine's local X server.

The existing posture classifier is unchanged. Accelerometer readings
are used only for screen rotation, never for posture classification.

TDE integration remains future work:
- Persistent per-user rotation preferences.
- Manual display rotation controls.
- Modifier-key tracking and communication with the daemon.
- Desktop integration and startup management.

Manual display rotation must remain available in every posture.

## Verification

All eight C++ tests pass:
- orientation
- screen-rotation
- rotation-policy
- rotation-control-state
- rotation-reader
- rotation-filter
- iio-reader
- posture

Latest result: 8/8 tests passed.

Runtime verification on the Getac V110G3:
- The rebuilt daemon reported `posture=TABLET` and
  `automatic_enabled=1`.
- It detected LANDSCAPE and then INVERTED_PORTRAIT after the device
  was physically rotated.
- The physical `eDP-1` display followed the detected orientation.
- The daemon was tested while connected over SSH with X11 forwarding;
  display application correctly targeted the local X server at `:0`.

## Remaining implementation work

1. Integrate TDE controls for rotation mode selection.
2. Implement persistent per-user rotation preferences.
3. Integrate manual display rotation controls.
4. Track the modifier key in TDE and send its state to the daemon.
5. Add reliable daemon startup/session integration for Devuan SysVinit
   and the desktop environment.

The working accelerometer mapping, posture gate, filter and display
application path should be preserved. The daemon must preserve the
last confirmed orientation when automatic updates are suspended.

Do not use accelerometer readings for posture classification.
Do not modify the completed posture classifier as part of screen
rotation work.
