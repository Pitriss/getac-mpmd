#include "mpmd/rotation_filter.hpp"

namespace mpmd {

ScreenRotationFilter::ScreenRotationFilter(
    std::chrono::milliseconds confirmation_time,
    std::chrono::milliseconds cooldown_time,
    std::chrono::milliseconds initial_confirmation_time)
    : confirmation_time_(confirmation_time),
      cooldown_time_(cooldown_time),
      initial_confirmation_time_(
          initial_confirmation_time < std::chrono::milliseconds::zero()
              ? confirmation_time
              : initial_confirmation_time) {
    if (confirmation_time_ < std::chrono::milliseconds::zero())
        confirmation_time_ = std::chrono::milliseconds::zero();
    if (cooldown_time_ < std::chrono::milliseconds::zero())
        cooldown_time_ = std::chrono::milliseconds::zero();
}

std::optional<ScreenRotation> ScreenRotationFilter::update(
    std::optional<ScreenRotation> candidate,
    Clock::time_point now) {

    if (!candidate) {
        pending_.reset();
        return current_;
    }

    if (candidate == current_) {
        pending_.reset();
        return current_;
    }

    if (current_ && now < cooldown_until_) {
        pending_.reset();
        return current_;
    }

    if (candidate != pending_) {
        pending_ = candidate;
        pending_since_ = now;
    }

    const auto required_confirmation_time = current_
        ? confirmation_time_
        : initial_confirmation_time_;

    if (now - pending_since_ >= required_confirmation_time) {
        const bool changing_existing_orientation = current_.has_value();
        current_ = pending_;
        pending_.reset();

        if (changing_existing_orientation)
            cooldown_until_ = now + cooldown_time_;
    }

    return current_;
}

void ScreenRotationFilter::reset() {
    current_.reset();
    pending_.reset();
    cooldown_until_ = Clock::time_point{};
}

std::optional<ScreenRotation> ScreenRotationFilter::current() const {
    return current_;
}

} // namespace mpmd
