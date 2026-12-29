#include "mpmd/rotation_filter.hpp"

#include <cassert>
#include <chrono>

int main() {
    using Filter = mpmd::ScreenRotationFilter;
    using Rotation = mpmd::ScreenRotation;
    using namespace std::chrono_literals;

    const auto start = Filter::Clock::time_point{};
    Filter filter{500ms, 0ms};

    // First orientation requires confirmation.
    assert(!filter.update(Rotation::landscape, start));
    assert(!filter.update(Rotation::landscape, start + 499ms));
    assert(filter.update(Rotation::landscape, start + 500ms)
           == Rotation::landscape);

    // A different orientation must remain stable for 500 ms.
    assert(filter.update(Rotation::portrait, start + 600ms)
           == Rotation::landscape);
    assert(filter.update(Rotation::portrait, start + 1099ms)
           == Rotation::landscape);
    assert(filter.update(Rotation::portrait, start + 1100ms)
           == Rotation::portrait);

    // Returning to the current orientation cancels a pending change.
    assert(filter.update(Rotation::inverted_landscape, start + 1200ms)
           == Rotation::portrait);
    assert(filter.update(Rotation::portrait, start + 1300ms)
           == Rotation::portrait);
    assert(filter.update(Rotation::inverted_landscape, start + 1400ms)
           == Rotation::portrait);
    assert(filter.update(Rotation::inverted_landscape, start + 1900ms)
           == Rotation::inverted_landscape);

    // An invalid reading cancels a pending change.
    assert(filter.update(Rotation::inverted_portrait, start + 2000ms)
           == Rotation::inverted_landscape);
    assert(filter.update(std::nullopt, start + 2200ms)
           == Rotation::inverted_landscape);
    assert(filter.update(Rotation::inverted_portrait, start + 2300ms)
           == Rotation::inverted_landscape);
    assert(filter.update(Rotation::inverted_portrait, start + 2800ms)
           == Rotation::inverted_portrait);

    // Reset clears both current and pending orientations.
    filter.reset();
    assert(!filter.current());
    assert(!filter.update(Rotation::landscape, start + 3000ms));

    // Cooldown starts after a confirmed change, not initial acquisition.
    Filter cooled{500ms, 1000ms};
    assert(!cooled.update(Rotation::landscape, start));
    assert(cooled.update(Rotation::landscape, start + 500ms)
           == Rotation::landscape);
    assert(cooled.update(Rotation::portrait, start + 600ms)
           == Rotation::landscape);
    assert(cooled.update(Rotation::portrait, start + 1100ms)
           == Rotation::portrait);
    // A competing orientation is ignored throughout the cooldown.
    assert(cooled.update(Rotation::inverted_landscape, start + 1500ms)
           == Rotation::portrait);
    assert(cooled.update(Rotation::inverted_landscape, start + 2099ms)
           == Rotation::portrait);
    // After cooldown, a fresh 500 ms confirmation is required.
    assert(cooled.update(Rotation::inverted_landscape, start + 2100ms)
           == Rotation::portrait);
    assert(cooled.update(Rotation::inverted_landscape, start + 2599ms)
           == Rotation::portrait);
    assert(cooled.update(Rotation::inverted_landscape, start + 2600ms)
           == Rotation::inverted_landscape);

    // Daemon startup requires two seconds of stable orientation.
    Filter startup{500ms, 1000ms, 2000ms};
    assert(!startup.update(Rotation::portrait, start));
    assert(!startup.update(Rotation::portrait, start + 1999ms));
    assert(startup.update(Rotation::portrait, start + 2000ms)
           == Rotation::portrait);

    // Later changes still use the normal 500 ms confirmation.
    assert(startup.update(Rotation::landscape, start + 2100ms)
           == Rotation::portrait);
    assert(startup.update(Rotation::landscape, start + 2600ms)
           == Rotation::landscape);

    // Zero confirmation time accepts immediately.
    Filter immediate{0ms};
    assert(immediate.update(Rotation::portrait, start)
           == Rotation::portrait);

    return 0;
}
