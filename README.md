# getac-mpmd C++ orientation core

This is the first native C++17 implementation milestone. It is deliberately
limited to the orientation math and calibrated posture matcher. It does not
touch the existing kernel button driver or the Python sensor-discovery
prototype.

## Build and test

```sh
sudo apt-get install build-essential cmake
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## Current model

A sample is a pair of 3D acceleration vectors, each expressed in the coordinate
frame of its own sensor. The classifier compares both vectors independently
against two user-calibrated reference signatures. It reports laptop/tablet
only when exactly one reference is inside both angular tolerances. An
intermediate, out-of-range, or ambiguous sample leaves the last confirmed
state unchanged. A configurable number of consecutive matching samples is
required before a state transition.

The two vectors are intentionally generic (`first`, `second`). The current
measurements show repeatable candidate streams, but do not yet prove the
physical mounting assignment or establish that accelerometers alone uniquely
resolve every possible combination of hinge inclination and display rotation.
Do not interpret this classifier as a continuous two-angle estimator.

## Deliberate limitations

* Calibration acquisition and persistence are not included yet.
* No sysfs/IIO reader or daemon is included yet.
* No ACPI lid-state reader is included yet.
* No TDE integration is included.
* No changes are made to the DKMS/button-driver repository.
* The physical keyboard and touchpad are outside this project's control and
  must remain enabled in every posture.

Next milestone: connect stable HID-identity sensor discovery to this core,
add calibration capture/storage, and validate signatures against the four
recorded mechanical configurations before assigning physical sensor roles.
