#include "mpmd/screen_rotation.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

using namespace mpmd;

int main() {
    // Captured reference quaternions, scaled by 0.0001.
    const Quaternion landscape{
        0.0678, -0.3633, -0.9281, 0.0453
    };
    const Quaternion portrait{
        -0.3156, -0.5433, -0.4160, 0.6574
    };
    const Quaternion inverted_landscape{
        -0.4711, -0.0251, -0.0291, 0.8812
    };
    const Quaternion inverted_portrait{
        -0.2162, 0.3142, 0.4649, 0.7990
    };

    const auto check = [](const Quaternion& q,
                          ScreenRotation expected,
                          double expected_angle) {
        const auto angle = screen_rotation_angle(q);
        assert(angle);
        assert(std::abs(*angle - expected_angle) < 3.0);

        const auto rotation = classify_screen_rotation(q);
        assert(rotation);
        assert(*rotation == expected);
    };

    check(landscape, ScreenRotation::landscape, 352.6);
    check(portrait, ScreenRotation::portrait, 87.8);
    check(inverted_landscape,
          ScreenRotation::inverted_landscape, 175.1);
    check(inverted_portrait,
          ScreenRotation::inverted_portrait, 265.7);

    assert(!screen_rotation_angle({0, 0, 0, 0}));
    assert(!screen_rotation_angle({0, 0, 0, 1}));
    assert(!classify_screen_rotation(
        landscape, 45.0));

    // The 35-degree tolerance leaves a rejection zone around
    // every 45-degree quadrant boundary.
    const auto quaternion_at = [](double degrees) {
        constexpr double pi = 3.14159265358979323846;
        const double radians = degrees * pi / 180.0;
        return Quaternion{
            std::cos(radians), -std::sin(radians), 0.0, 1.0
        };
    };

    assert(classify_screen_rotation(quaternion_at(34.0))
           == ScreenRotation::landscape);
    assert(!classify_screen_rotation(quaternion_at(45.0)));
    assert(classify_screen_rotation(quaternion_at(56.0))
           == ScreenRotation::portrait);
    assert(!classify_screen_rotation(quaternion_at(135.0)));
    assert(!classify_screen_rotation(quaternion_at(225.0)));
    assert(!classify_screen_rotation(quaternion_at(315.0)));

    std::cout << "screen rotation tests passed\n";
}
