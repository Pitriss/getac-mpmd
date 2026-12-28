# C++ IIO reader milestone

This patch adds `mpmd-sensors`, a diagnostic reader for the four observed
Getac accelerometer HID identities. It resolves each IIO symlink and matches
the exact HID path component, so Linux IIO device numbers may change freely.

Build from the repository root:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Run the live reader:

```sh
./build/mpmd-sensors
```

The program prints raw counts, scale, and converted m/s² for every recognized
accelerometer. It exits nonzero and reports missing or invalid sensors rather
than silently substituting another device.

The reader currently requires all four known HID identities to be present for
a successful exit. It retains any valid readings when another sensor is
missing, which is useful for diagnostics. It does not yet assign physical
base/display roles or classify postures.
