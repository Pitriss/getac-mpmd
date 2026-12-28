#include "mpmd/posture.hpp"

#include <cassert>
#include <cmath>

int main() {
    using namespace mpmd;

    const Vec3 laptop_a{0.0, -1.0, 0.0};
    const Vec3 laptop_b{0.0, 0.0, 1.0};
    const Vec3 tablet_a{0.0, 0.0, -1.0};
    const Vec3 tablet_b{0.0, 0.0, 1.0};

    assert(std::abs(tablet_position_angle(laptop_a, laptop_b) - 90.0) < 0.001);
    assert(std::abs(tablet_position_angle(tablet_a, tablet_b) - 180.0) < 0.001);

    TabletCalibration calibration;
    calibration.reference_angle_deg = 180.0;
    calibration.enter_tolerance_deg = 10.0;
    calibration.exit_tolerance_deg = 20.0;
    calibration.confirmations = 3;

    TabletDetector detector(calibration);
    assert(!detector.is_tablet());

    detector.update(179.0);
    detector.update(179.0);
    assert(!detector.is_tablet());
    detector.update(179.0);
    assert(detector.is_tablet());

    // Hysteresis: remain in tablet mode inside the wider exit margin.
    detector.update(160.0);
    detector.update(160.0);
    assert(detector.is_tablet());

    // Three consecutive readings outside the exit margin leave tablet mode.
    detector.update(158.0);
    detector.update(158.0);
    assert(detector.is_tablet());
    detector.update(158.0);
    assert(!detector.is_tablet());

    assert(determine_mode(LidState::open, true) == DeviceMode::tablet);
    assert(determine_mode(LidState::open, false) == DeviceMode::laptop);
    assert(determine_mode(LidState::closed, true) == DeviceMode::closed_laptop);
    assert(determine_mode(LidState::closed, false) == DeviceMode::closed_laptop);
    assert(determine_mode(LidState::unknown, true) == DeviceMode::unavailable);
    assert(determine_mode(LidState::unknown, false) == DeviceMode::unavailable);

    detector.reset();
    assert(!detector.is_tablet());

    return 0;
}
