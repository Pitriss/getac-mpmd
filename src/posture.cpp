#include "mpmd/posture.hpp"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <fstream>
#include <string>

namespace mpmd {

double tablet_position_angle(const Vec3& pair_a, const Vec3& pair_b) {
    return angular_distance_deg(pair_a, pair_b);
}

LidState read_lid_state(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) return LidState::unknown;

    std::string line;
    while (std::getline(input, line)) {
        const auto marker = line.find("state:");
        if (marker == std::string::npos) continue;

        std::string value = line.substr(marker + 6);
        value.erase(0, value.find_first_not_of(" \t\r\n"));
        value.erase(value.find_last_not_of(" \t\r\n") + 1);

        std::transform(value.begin(), value.end(), value.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        if (value == "open") return LidState::open;
        if (value == "closed") return LidState::closed;
        return LidState::unknown;
    }
    return LidState::unknown;
}

TabletDetector::TabletDetector(TabletCalibration calibration)
    : calibration_(calibration) {
    calibration_.confirmations = std::max(1u, calibration_.confirmations);
}

bool TabletDetector::update(double angle) {
    if (!std::isfinite(angle) ||
        calibration_.enter_tolerance_deg < 0.0 ||
        calibration_.exit_tolerance_deg < calibration_.enter_tolerance_deg) {
        pending_.reset();
        pending_count_ = 0;
        return current_;
    }

    const double error = std::abs(angle - calibration_.reference_angle_deg);
    std::optional<bool> candidate;

    if (!current_ && error <= calibration_.enter_tolerance_deg)
        candidate = true;
    else if (current_ && error > calibration_.exit_tolerance_deg)
        candidate = false;

    if (!candidate) {
        pending_.reset();
        pending_count_ = 0;
        return current_;
    }

    if (pending_ != candidate) {
        pending_ = candidate;
        pending_count_ = 1;
    } else {
        ++pending_count_;
    }

    if (pending_count_ >= calibration_.confirmations) {
        current_ = *candidate;
        pending_.reset();
        pending_count_ = 0;
    }

    return current_;
}

void TabletDetector::reset() {
    current_ = false;
    pending_.reset();
    pending_count_ = 0;
}

DeviceMode determine_mode(LidState lid, bool tablet_position) {
    if (lid == LidState::closed) return DeviceMode::closed_laptop;
    if (lid == LidState::unknown) return DeviceMode::unavailable;
    return tablet_position ? DeviceMode::tablet : DeviceMode::laptop;
}

const char* to_string(DeviceMode mode) {
    switch (mode) {
        case DeviceMode::laptop: return "LAPTOP";
        case DeviceMode::tablet: return "TABLET";
        case DeviceMode::closed_laptop: return "CLOSED_LAPTOP";
        case DeviceMode::unavailable: return "UNAVAILABLE";
    }
    return "UNAVAILABLE";
}

} // namespace mpmd
