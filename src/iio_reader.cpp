#include "mpmd/iio_reader.hpp"

#include <array>
#include <cmath>
#include <fstream>
#include <set>
#include <sstream>
#include <system_error>

namespace mpmd {
namespace {

const std::array<std::string, 4> expected_hids{
    "HID-SENSOR-200073.20.auto",
    "HID-SENSOR-200073.21.auto",
    "HID-SENSOR-200073.29.auto",
    "HID-SENSOR-200073.30.auto"
};

bool read_text(const std::filesystem::path& path, std::string& value,
               std::string& error) {
    std::ifstream input(path);
    if (!input) {
        error = "cannot open " + path.string();
        return false;
    }
    if (!std::getline(input, value)) {
        error = "empty or unreadable file " + path.string();
        return false;
    }
    return true;
}

bool parse_integer(const std::string& text, long long& value) {
    std::istringstream stream(text);
    stream >> value;
    if (!stream) return false;
    stream >> std::ws;
    return stream.eof();
}

bool parse_double(const std::string& text, double& value) {
    std::istringstream stream(text);
    stream >> value;
    if (!stream || !std::isfinite(value)) return false;
    stream >> std::ws;
    return stream.eof();
}

bool read_integer_file(const std::filesystem::path& base,
                       const char* name, long long& value,
                       std::string& error) {
    std::string text;
    if (!read_text(base / name, text, error)) return false;
    if (!parse_integer(text, value)) {
        error = "invalid integer in " + (base / name).string();
        return false;
    }
    return true;
}

bool read_double_file(const std::filesystem::path& base,
                      const char* name, double& value,
                      std::string& error) {
    std::string text;
    if (!read_text(base / name, text, error)) return false;
    if (!parse_double(text, value) || value <= 0.0) {
        error = "invalid positive scale in " + (base / name).string();
        return false;
    }
    return true;
}

std::string hid_from_path(const std::filesystem::path& path) {
    for (const auto& component : path) {
        const auto part = component.string();
        for (const auto& expected : expected_hids) {
            if (part == expected) return expected;
        }
    }
    return {};
}

} // namespace

SensorReadResult read_accelerometers(const std::filesystem::path& iio_root) {
    SensorReadResult result;
    std::set<std::string> found;

    std::error_code ec;
    std::filesystem::directory_iterator it(iio_root, ec);
    if (ec) {
        result.errors.push_back("cannot enumerate " + iio_root.string() +
                                ": " + ec.message());
        return result;
    }

    for (const auto& entry : it) {
        const auto name_path = entry.path() / "name";
        std::string device_name, error;
        if (!read_text(name_path, device_name, error) || device_name != "accel_3d")
            continue;

        const auto resolved = std::filesystem::canonical(entry.path(), ec);
        if (ec) {
            result.errors.push_back("cannot resolve " + entry.path().string() +
                                    ": " + ec.message());
            ec.clear();
            continue;
        }

        const std::string hid = hid_from_path(resolved);
        if (hid.empty()) continue;
        if (!found.insert(hid).second) {
            result.errors.push_back("duplicate IIO device for " + hid);
            continue;
        }

        SensorReading reading;
        reading.hid_identity = hid;
        reading.sysfs_path = entry.path();

        bool valid =
            read_integer_file(entry.path(), "in_accel_x_raw", reading.raw_x, error) &&
            read_integer_file(entry.path(), "in_accel_y_raw", reading.raw_y, error) &&
            read_integer_file(entry.path(), "in_accel_z_raw", reading.raw_z, error) &&
            read_double_file(entry.path(), "in_accel_scale", reading.scale, error);

        if (!valid) {
            result.errors.push_back(hid + ": " + error);
            continue;
        }

        reading.acceleration_m_s2 = {
            static_cast<double>(reading.raw_x) * reading.scale,
            static_cast<double>(reading.raw_y) * reading.scale,
            static_cast<double>(reading.raw_z) * reading.scale
        };
        result.sensors.push_back(std::move(reading));
    }

    for (const auto& expected : expected_hids) {
        if (found.find(expected) == found.end())
            result.errors.push_back("missing sensor " + expected);
    }
    return result;
}

} // namespace mpmd
