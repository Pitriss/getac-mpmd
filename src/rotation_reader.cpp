#include "mpmd/rotation_reader.hpp"

#include <cmath>
#include <fstream>
#include <sstream>
#include <system_error>

namespace mpmd {
namespace {

bool read_text(const std::filesystem::path& path,
               std::string& value,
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

bool parse_quaternion(const std::string& text, Quaternion& q) {
    std::istringstream input(text);

    if (!(input >> q.x >> q.y >> q.z >> q.w))
        return false;

    input >> std::ws;
    if (!input.eof())
        return false;

    const double norm = std::sqrt(
        q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w);

    return std::isfinite(norm) && norm > 1e-12;
}

std::string hid_from_path(const std::filesystem::path& path) {
    for (const auto& component : path) {
        const auto part = component.string();
        if (part.rfind("HID-SENSOR-20008a.", 0) == 0)
            return part;
    }
    return {};
}

} // namespace

RotationReadResult read_screen_orientation(
    const std::filesystem::path& iio_root) {

    RotationReadResult result;
    std::error_code ec;

    std::filesystem::directory_iterator it(iio_root, ec);
    if (ec) {
        result.error = "cannot enumerate " + iio_root.string() +
                       ": " + ec.message();
        return result;
    }

    for (const auto& entry : it) {
        std::string name;
        std::string error;

        if (!read_text(entry.path() / "name", name, error) ||
            name != "dev_rotation")
            continue;

        const auto resolved =
            std::filesystem::canonical(entry.path(), ec);

        if (ec) {
            result.error = "cannot resolve " + entry.path().string() +
                           ": " + ec.message();
            ec.clear();
            continue;
        }

        const std::string hid = hid_from_path(resolved);
        if (hid.empty())
            continue;

        std::string raw;
        if (!read_text(entry.path() / "in_rot_quaternion_raw",
                       raw, error)) {
            result.error = error;
            continue;
        }

        Quaternion q;
        if (!parse_quaternion(raw, q)) {
            result.error = "invalid quaternion in " +
                           (entry.path() / "in_rot_quaternion_raw").string();
            continue;
        }

        result.quaternion = q;
        result.hid_identity = hid;
        result.sysfs_path = entry.path();
        result.error.clear();
        return result;
    }

    if (result.error.empty())
        result.error = "no usable dev_rotation IIO device found";

    return result;
}

} // namespace mpmd
