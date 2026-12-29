#include "mpmd/rotation_policy.hpp"

#include <cassert>
#include <iostream>

using namespace mpmd;

int main() {
    // Automatic mode is permitted only in TABLET posture.
    assert(automatic_rotation_enabled(
        DeviceMode::tablet, RotationMode::automatic));
    assert(!automatic_rotation_enabled(
        DeviceMode::laptop, RotationMode::automatic));
    assert(!automatic_rotation_enabled(
        DeviceMode::closed_laptop, RotationMode::automatic));
    assert(!automatic_rotation_enabled(
        DeviceMode::unavailable, RotationMode::automatic));

    // Manual mode never enables sensor-driven rotation.
    assert(!automatic_rotation_enabled(
        DeviceMode::tablet, RotationMode::manual));
    assert(!automatic_rotation_enabled(
        DeviceMode::laptop, RotationMode::manual));

    // Hold-to-rotate is enabled only while the modifier is held
    // and posture is TABLET.
    assert(automatic_rotation_enabled(
        DeviceMode::tablet, RotationMode::hold_to_rotate, true));
    assert(!automatic_rotation_enabled(
        DeviceMode::tablet, RotationMode::hold_to_rotate, false));
    assert(!automatic_rotation_enabled(
        DeviceMode::laptop, RotationMode::hold_to_rotate, true));
    assert(!automatic_rotation_enabled(
        DeviceMode::closed_laptop, RotationMode::hold_to_rotate, true));
    assert(!automatic_rotation_enabled(
        DeviceMode::unavailable, RotationMode::hold_to_rotate, true));

    std::cout << "rotation policy tests passed\n";
}
