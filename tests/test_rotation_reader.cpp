#include "mpmd/rotation_reader.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

static void write(const fs::path& path, const std::string& value) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path);
    out << value << '\n';
}

int main() {
    const fs::path base =
        fs::temp_directory_path() / "mpmd-rotation-reader-test";
    const fs::path root = base / "iio";
    const fs::path device =
        base / "physical" / "HID-SENSOR-20008a.26.auto" / "iio:device42";

    std::error_code ec;
    fs::remove_all(base, ec);
    fs::create_directories(root);
    fs::create_directories(device);

    write(device / "name", "dev_rotation");
    write(device / "in_rot_quaternion_raw", "-33 132 3449 9385");
    fs::create_directory_symlink(device, root / "iio:device7");

    auto result = mpmd::read_screen_orientation(root);
    assert(result);
    assert(result.hid_identity == "HID-SENSOR-20008a.26.auto");
    assert(result.sysfs_path.filename() == "iio:device7");
    assert(result.quaternion.x == -33.0);
    assert(result.quaternion.y == 132.0);
    assert(result.quaternion.z == 3449.0);
    assert(result.quaternion.w == 9385.0);

    // Reject malformed and zero-length quaternions.
    write(device / "in_rot_quaternion_raw", "-33 132 invalid 9385");
    result = mpmd::read_screen_orientation(root);
    assert(!result);

    write(device / "in_rot_quaternion_raw", "0 0 0 0");
    result = mpmd::read_screen_orientation(root);
    assert(!result);

    // Reject missing device directories.
    result = mpmd::read_screen_orientation(base / "missing");
    assert(!result);

    fs::remove_all(base, ec);
    std::cout << "rotation reader tests passed\n";
}
