#pragma once

#include "mpmd/screen_rotation.hpp"

#include <chrono>
#include <optional>

namespace mpmd {

class ScreenRotationFilter {
public:
    using Clock = std::chrono::steady_clock;

    explicit ScreenRotationFilter(
        std::chrono::milliseconds confirmation_time =
            std::chrono::milliseconds{500},
        std::chrono::milliseconds cooldown_time =
            std::chrono::milliseconds{1000},
        std::chrono::milliseconds initial_confirmation_time =
            std::chrono::milliseconds{-1});

    std::optional<ScreenRotation> update(
        std::optional<ScreenRotation> candidate,
        Clock::time_point now = Clock::now());

    void reset();

    std::optional<ScreenRotation> current() const;

private:
    std::chrono::milliseconds confirmation_time_;
    std::chrono::milliseconds cooldown_time_;
    std::chrono::milliseconds initial_confirmation_time_;
    Clock::time_point cooldown_until_{};
    std::optional<ScreenRotation> current_;
    std::optional<ScreenRotation> pending_;
    Clock::time_point pending_since_{};
};

} // namespace mpmd
