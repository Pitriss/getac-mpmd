#pragma once

#include "mpmd/screen_rotation.hpp"

#include <filesystem>
#include <string>

namespace mpmd {

struct RotationReadResult {
    Quaternion quaternion;
    std::string hid_identity;
    std::filesystem::path sysfs_path;
    std::string error;

    explicit operator bool() const {
        return error.empty();
    }
};

// Discovers dev_rotation devices by their IIO name.
// Device numbers are deliberately ignored.
RotationReadResult read_screen_orientation(
    const std::filesystem::path& iio_root = "/sys/bus/iio/devices");

} // namespace mpmd
