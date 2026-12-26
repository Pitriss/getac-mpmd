"""Command-line interface for getac-mpmd."""

from __future__ import annotations

import argparse
import json
from pathlib import Path

from . import __version__
from .sensors import discover_accelerometers


def _parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="getac-mpmd",
        description="Inspect Getac MPMD sensor hardware.",
    )
    parser.add_argument("--version", action="version", version=__version__)
    subparsers = parser.add_subparsers(dest="command", required=True)

    sensors = subparsers.add_parser(
        "sensors",
        help="discover and read supported IIO accelerometers",
    )
    sensors.add_argument(
        "--sysfs-root",
        type=Path,
        default=Path("/sys/bus/iio/devices"),
        help=argparse.SUPPRESS,
    )
    sensors.add_argument(
        "--json",
        action="store_true",
        help="print machine-readable JSON",
    )
    return parser


def main() -> int:
    args = _parser().parse_args()

    if args.command == "sensors":
        devices = discover_accelerometers(args.sysfs_root)
        if args.json:
            print(json.dumps([device.to_dict() for device in devices], indent=2))
        elif not devices:
            print("No supported HID accelerometers found.")
        else:
            for device in devices:
                print(device.hid_identity)
                print(f"  hub:   {device.hub_identity or 'unknown'}")
                print(f"  raw:   x={device.x_raw} y={device.y_raw} z={device.z_raw}")
                if device.scale is None:
                    print("  scale: unavailable")
                    print("  m/s²:  unavailable")
                else:
                    print(f"  scale: {device.scale:g} m/s² per count")
                    print(
                        "  m/s²:  "
                        f"x={device.x_ms2:.5f} "
                        f"y={device.y_ms2:.5f} "
                        f"z={device.z_ms2:.5f}"
                    )
                print(f"  path:  {device.sysfs_path}")
        return 0

    return 2


if __name__ == "__main__":
    raise SystemExit(main())
