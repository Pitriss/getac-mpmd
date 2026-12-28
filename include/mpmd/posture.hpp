#pragma once

#include "mpmd/orientation.hpp"

#include <filesystem>
#include <optional>

namespace mpmd {

enum class LidState { open, closed, unknown };
enum class DeviceMode { laptop, tablet, closed_laptop, unavailable };

struct TabletCalibration {
    double reference_angle_deg{180.0};
    double enter_tolerance_deg{12.0};
    double exit_tolerance_deg{18.0};
    unsigned confirmations{3};
};

double tablet_position_angle(const Vec3& pair_a, const Vec3& pair_b);
LidState read_lid_state(
    const std::filesystem::path& path = "/proc/acpi/button/lid/LID0/state");

class TabletDetector {
public:
    explicit TabletDetector(TabletCalibration calibration);
    bool update(double measured_angle_deg);
    bool is_tablet() const { return current_; }
    void reset();

private:
    TabletCalibration calibration_;
    bool current_{false};
    std::optional<bool> pending_;
    unsigned pending_count_{0};
};

DeviceMode determine_mode(LidState lid, bool tablet_position);
const char* to_string(DeviceMode mode);

} // namespace mpmd
