#pragma once

#include <optional>

namespace mpmd {

struct Quaternion {
    double x{};
    double y{};
    double z{};
    double w{};
};

enum class ScreenRotation {
    landscape = 0,
    portrait = 90,
    inverted_landscape = 180,
    inverted_portrait = 270
};

// Returns the projected screen angle in degrees, in [0, 360).
// Returns nullopt for invalid or unsuitable quaternion readings.
std::optional<double> screen_rotation_angle(
    const Quaternion& quaternion,
    double min_projection = 0.25
);

// Selects the nearest display quadrant if within the given tolerance.
std::optional<ScreenRotation> classify_screen_rotation(
    const Quaternion& quaternion,
    double tolerance_degrees = 35.0,
    double min_projection = 0.25
);

} // namespace mpmd
