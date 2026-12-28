#pragma once

#include "mpmd/orientation.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace mpmd {

struct SensorReading {
    std::string hid_identity;
    std::filesystem::path sysfs_path;
    long long raw_x{};
    long long raw_y{};
    long long raw_z{};
    double scale{};
    Vec3 acceleration_m_s2;
};

struct SensorReadResult {
    std::vector<SensorReading> sensors;
    std::vector<std::string> errors;
};

// Searches the IIO device directory. Device numbers are deliberately ignored;
// the HID identity is extracted from each device's resolved sysfs path.
SensorReadResult read_accelerometers(
    const std::filesystem::path& iio_root = "/sys/bus/iio/devices");

} // namespace mpmd
