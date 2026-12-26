import tempfile
import unittest
from pathlib import Path

from getac_mpmd.sensors import _stable_identity, discover_accelerometers


class StableIdentityTests(unittest.TestCase):
    def test_extracts_hid_and_parent_hub(self):
        path = (
            "/sys/devices/pci0000:00/0000:00:13.0/"
            "{33AECD58-B679-4E54-9BD9-A04D34F0C226}/"
            "001F:8087:0AC2.0003/HID-SENSOR-200073.21.auto/iio:device10"
        )
        self.assertEqual(
            _stable_identity(path),
            ("HID-SENSOR-200073.21.auto", "001F:8087:0AC2.0003"),
        )

    def test_rejects_unrecognized_path(self):
        self.assertEqual(_stable_identity("/sys/devices/iio:device4"), (None, None))


class DiscoveryTests(unittest.TestCase):
    def test_discovers_by_hid_path_not_iio_number(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            real = (
                root / "devices" / "001F:8087:0AC2.0003"
                / "HID-SENSOR-200073.21.auto" / "iio:device87"
            )
            real.mkdir(parents=True)
            (real / "name").write_text("accel_3d")
            (real / "in_accel_x_raw").write_text("100")
            (real / "in_accel_y_raw").write_text("-200")
            (real / "in_accel_z_raw").write_text("300")
            (real / "in_accel_scale").write_text("0.000009806")

            (root / "iio:device2").symlink_to(real, target_is_directory=True)

            devices = discover_accelerometers(root)
            self.assertEqual(len(devices), 1)
            self.assertEqual(devices[0].hid_identity, "HID-SENSOR-200073.21.auto")
            self.assertEqual(devices[0].hub_identity, "001F:8087:0AC2.0003")
            self.assertEqual(devices[0].x_raw, 100)
            self.assertAlmostEqual(devices[0].x_ms2, 0.0009806)


if __name__ == "__main__":
    unittest.main()
