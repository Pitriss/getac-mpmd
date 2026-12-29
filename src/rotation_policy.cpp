#include "mpmd/rotation_policy.hpp"

namespace mpmd {

bool automatic_rotation_enabled(
    DeviceMode posture,
    RotationMode mode,
    bool modifier_held) {

    if (posture != DeviceMode::tablet)
        return false;

    switch (mode) {
    case RotationMode::automatic:
        return true;

    case RotationMode::manual:
        return false;

    case RotationMode::hold_to_rotate:
        return modifier_held;
    }

    return false;
}

} // namespace mpmd
