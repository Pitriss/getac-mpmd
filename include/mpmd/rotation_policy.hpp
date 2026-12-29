#pragma once

#include "mpmd/posture.hpp"

namespace mpmd {

enum class RotationMode {
    automatic,
    manual,
    hold_to_rotate
};

// Whether sensor-driven rotation may be applied right now.
// Manual display rotation is deliberately outside this policy.
bool automatic_rotation_enabled(
    DeviceMode posture,
    RotationMode mode,
    bool modifier_held = false
);

} // namespace mpmd
