#pragma once

#include "mpmd/rotation_policy.hpp"

namespace mpmd {

class RotationControlState {
public:
    explicit RotationControlState(
        RotationMode mode = RotationMode::automatic);

    void set_mode(RotationMode mode);
    RotationMode mode() const;

    void set_modifier_held(bool held);
    bool modifier_held() const;

    bool automatic_enabled(DeviceMode posture) const;

private:
    RotationMode mode_;
    bool modifier_held_{false};
};

} // namespace mpmd
