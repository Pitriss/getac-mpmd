"""Read-only discovery and sampling of Getac accelerometers.

IIO device numbers are allocated dynamically by the kernel. Discovery therefore
uses the HID sensor identity in the resolved sysfs path, never iio:deviceN.
"""

from __future__ import annotations

from dataclasses import asdict, dataclass
from pathlib import Path
import re
from typing import Optional


_HID_SENSOR_RE = re.compile(r"(HID-SENSOR-200073\.\d+\.auto)")
_HUB_RE = re.compile(r"([0-9A-Fa-f]{4}:[0-9A-Fa-f]{4}:[0-9A-Fa-f]{4}\.[0-9]+)")


@dataclass(frozen=True)
class Accelerometer:
    """Stable identity and current sample for one HID accelerometer."""

    hid_identity: str
    hub_identity: Optional[str]
    iio_name: str
    sysfs_path: str
    x_raw: int
    y_raw: int
    z_raw: int
    scale: Optional[float]

    @property
    def x_ms2(self) -> Optional[float]:
        return None if self.scale is None else self.x_raw * self.scale

    @property
    def y_ms2(self) -> Optional[float]:
        return None if self.scale is None else self.y_raw * self.scale

    @property
    def z_ms2(self) -> Optional[float]:
        return None if self.scale is None else self.z_raw * self.scale

    def to_dict(self) -> dict:
        result = asdict(self)
        result["acceleration_ms2"] = {
            "x": self.x_ms2,
            "y": self.y_ms2,
            "z": self.z_ms2,
        }
        return result


def _read_text(path: Path) -> Optional[str]:
    try:
        return path.read_text(encoding="ascii").strip()
    except (OSError, UnicodeError):
        return None


def _read_int(path: Path) -> int:
    value = _read_text(path)
    if value is None:
        raise OSError(f"cannot read {path}")
    try:
        return int(value)
    except ValueError as exc:
        raise ValueError(f"invalid integer in {path}: {value!r}") from exc


def _stable_identity(resolved_path: str) -> tuple[Optional[str], Optional[str]]:
    hid_match = _HID_SENSOR_RE.search(resolved_path)
    if not hid_match:
        return None, None

    before_hid = resolved_path[:hid_match.start()]
    hub_matches = list(_HUB_RE.finditer(before_hid))
    hub = hub_matches[-1].group(1) if hub_matches else None
    return hid_match.group(1), hub


def discover_accelerometers(
    sysfs_root: Path = Path("/sys/bus/iio/devices"),
) -> list[Accelerometer]:
    """Discover and sample matching HID accelerometers under *sysfs_root*.

    Devices without a recognized HID sensor identity are ignored. Individual
    disappearing or unreadable devices are skipped because sysfs can change
    while hardware is being enumerated.
    """
    found: list[Accelerometer] = []

    try:
        entries = sorted(sysfs_root.glob("iio:device*"))
    except OSError:
        return found

    for entry in entries:
        if _read_text(entry / "name") != "accel_3d":
            continue

        resolved = str(entry.resolve())
        hid_identity, hub_identity = _stable_identity(resolved)
        if hid_identity is None:
            continue

        try:
            x_raw = _read_int(entry / "in_accel_x_raw")
            y_raw = _read_int(entry / "in_accel_y_raw")
            z_raw = _read_int(entry / "in_accel_z_raw")
        except (OSError, ValueError):
            continue

        scale_text = _read_text(entry / "in_accel_scale")
        try:
            scale = float(scale_text) if scale_text is not None else None
        except ValueError:
            scale = None

        found.append(Accelerometer(
            hid_identity=hid_identity,
            hub_identity=hub_identity,
            iio_name="accel_3d",
            sysfs_path=resolved,
            x_raw=x_raw,
            y_raw=y_raw,
            z_raw=z_raw,
            scale=scale,
        ))

    return found
