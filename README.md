# getac-mpmd

Userspace sensor and tablet-mode support for Getac MPMD devices.

This project is independent of the `getac-mpmd-dkms` kernel-button driver.
It does not modify button events, key mappings, ACPI notifications, or DKMS
configuration.

## Current status

The initial implementation provides read-only discovery and sampling of HID
accelerometers exposed through Linux IIO. Discovery uses the HID identity in
the resolved sysfs path, not the dynamically assigned `iio:deviceN` number.

No sensor is yet assumed to be physically mounted in the base or display.
That mapping must be established through measurements before relative
orientation or laptop/tablet classification is implemented.

## Development

Requires Python 3.9 or newer. There are no runtime third-party dependencies.

```sh
python3 -m pip install --user .
getac-mpmd sensors
getac-mpmd sensors --json
python3 -m unittest discover -s tests
```

The `--sysfs-root` option is intended for tests and development.
