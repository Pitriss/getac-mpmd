#include "mpmd/rotation_control_state.hpp"

namespace mpmd {

RotationControlState::RotationControlState(RotationMode mode)
    : mode_(mode) {
}

void RotationControlState::set_mode(RotationMode mode) {
    mode_ = mode;
}

RotationMode RotationControlState::mode() const {
    return mode_;
}

void RotationControlState::set_modifier_held(bool held) {
    modifier_held_ = held;
}

bool RotationControlState::modifier_held() const {
    return modifier_held_;
}

bool RotationControlState::automatic_enabled(DeviceMode posture) const {
    return automatic_rotation_enabled(posture, mode_, modifier_held_);
}

} // namespace mpmd
