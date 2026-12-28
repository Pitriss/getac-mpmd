#include "mpmd/iio_reader.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

static void write(const fs::path& p, const std::string& value) {
    fs::create_directories(p.parent_path());
    std::ofstream out(p);
    out << value << '\n';
}

int main() {
    const fs::path base = fs::temp_directory_path() / "mpmd-iio-reader-test";
    std::error_code ec;
    fs::remove_all(base, ec);

    const std::string hid = "HID-SENSOR-200073.20.auto";
    const fs::path sensor = base / "physical" / hid / "iio:device42";
    const fs::path root = base / "iio";
    fs::create_directories(root);
    fs::create_directories(sensor);

    write(sensor / "name", "accel_3d");
    write(sensor / "in_accel_x_raw", "1000");
    write(sensor / "in_accel_y_raw", "-2000");
    write(sensor / "in_accel_z_raw", "3000");
    write(sensor / "in_accel_scale", "0.000009806");
    fs::create_directory_symlink(sensor, root / "iio:device7");

    const auto result = mpmd::read_accelerometers(root);
    assert(result.sensors.size() == 1);
    assert(result.sensors[0].hid_identity == hid);
    assert(result.sensors[0].raw_y == -2000);
    assert(result.sensors[0].sysfs_path.filename() == "iio:device7");
    assert(result.sensors[0].acceleration_m_s2.z > 0.029);
    assert(result.sensors[0].acceleration_m_s2.z < 0.030);
    assert(result.errors.size() == 3); // the other three expected HID sensors

    fs::remove_all(base, ec);
    std::cout << "IIO reader tests passed\n";
}
