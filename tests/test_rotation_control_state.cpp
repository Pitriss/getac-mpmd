#include "mpmd/rotation_control_state.hpp"

#include <cassert>
#include <iostream>

using namespace mpmd;

int main() {
    RotationControlState control;

    assert(control.mode() == RotationMode::automatic);
    assert(!control.modifier_held());

    // Automatic mode is restricted to TABLET posture.
    assert(control.automatic_enabled(DeviceMode::tablet));
    assert(!control.automatic_enabled(DeviceMode::laptop));
    assert(!control.automatic_enabled(DeviceMode::closed_laptop));
    assert(!control.automatic_enabled(DeviceMode::unavailable));

    // Manual mode never enables automatic rotation.
    control.set_mode(RotationMode::manual);
    assert(!control.automatic_enabled(DeviceMode::tablet));
    control.set_modifier_held(true);
    assert(!control.automatic_enabled(DeviceMode::tablet));

    // Hold-to-rotate requires both TABLET posture and the modifier.
    control.set_mode(RotationMode::hold_to_rotate);
    assert(control.modifier_held());
    assert(control.automatic_enabled(DeviceMode::tablet));
    assert(!control.automatic_enabled(DeviceMode::laptop));
    assert(!control.automatic_enabled(DeviceMode::closed_laptop));
    assert(!control.automatic_enabled(DeviceMode::unavailable));

    // Releasing the modifier freezes automatic updates.
    control.set_modifier_held(false);
    assert(!control.automatic_enabled(DeviceMode::tablet));
    assert(!control.modifier_held());

    // Changing mode does not silently alter modifier state.
    control.set_modifier_held(true);
    control.set_mode(RotationMode::manual);
    assert(control.modifier_held());
    assert(!control.automatic_enabled(DeviceMode::tablet));

    control.set_mode(RotationMode::automatic);
    assert(control.automatic_enabled(DeviceMode::tablet));
    assert(!control.automatic_enabled(DeviceMode::laptop));

    std::cout << "rotation control state tests passed\\n";
}
