#include "mpmd/screen_rotation.hpp"

#include <algorithm>
#include <cmath>

namespace mpmd {
namespace {
constexpr double pi = 3.14159265358979323846;

std::optional<Quaternion> normalized(const Quaternion& q) {
    const double n = std::sqrt(
        q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w);

    if (!std::isfinite(n) || n < 1e-12)
        return std::nullopt;

    return Quaternion{
        q.x/n, q.y/n, q.z/n, q.w/n
    };
}
}

std::optional<double> screen_rotation_angle(
    const Quaternion& input,
    double min_projection) {

    if (!std::isfinite(min_projection) ||
        min_projection < 0.0 || min_projection > 1.0)
        return std::nullopt;

    const auto value = normalized(input);
    if (!value)
        return std::nullopt;

    const auto& q = *value;

    // Transform world-up (0, 0, 1) into device coordinates
    // using the inverse of the orientation quaternion.
    const double gx = 2.0 * (q.x*q.z - q.w*q.y);
    const double gy = 2.0 * (q.y*q.z + q.w*q.x);
    const double projection = std::hypot(gx, gy);

    if (!std::isfinite(projection) || projection < min_projection)
        return std::nullopt;

    double angle = std::atan2(gx, gy) * 180.0 / pi;

    if (angle < 0.0)
        angle += 360.0;

    return angle;
}

std::optional<ScreenRotation> classify_screen_rotation(
    const Quaternion& quaternion,
    double tolerance_degrees,
    double min_projection) {

    if (!std::isfinite(tolerance_degrees) ||
        tolerance_degrees < 0.0 || tolerance_degrees >= 45.0)
        return std::nullopt;

    const auto angle = screen_rotation_angle(
        quaternion, min_projection);

    if (!angle)
        return std::nullopt;

    const int quadrant = static_cast<int>(
        std::round(*angle / 90.0)) % 4;

    const double target = quadrant * 90.0;
    double error = std::abs(*angle - target);
    error = std::min(error, 360.0 - error);

    if (error > tolerance_degrees)
        return std::nullopt;

    switch (quadrant) {
    case 0: return ScreenRotation::landscape;
    case 1: return ScreenRotation::portrait;
    case 2: return ScreenRotation::inverted_landscape;
    case 3: return ScreenRotation::inverted_portrait;
    }

    return std::nullopt;
}

} // namespace mpmd
