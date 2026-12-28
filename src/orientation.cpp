#include "mpmd/orientation.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace mpmd {
namespace { constexpr double pi = 3.14159265358979323846; }

double Vec3::norm() const { return std::sqrt(x*x + y*y + z*z); }

std::optional<Vec3> Vec3::normalized() const {
    const double n = norm();
    if (!std::isfinite(n) || n < 1e-12) return std::nullopt;
    return Vec3{x/n, y/n, z/n};
}

double angular_distance_deg(const Vec3& a, const Vec3& b) {
    const auto na = a.normalized();
    const auto nb = b.normalized();
    if (!na || !nb) return std::numeric_limits<double>::infinity();
    const double dot = std::clamp(na->x*nb->x + na->y*nb->y + na->z*nb->z, -1.0, 1.0);
    return std::acos(dot) * 180.0 / pi;
}

MatchResult compare(const Signature& sample,
                    const Calibration& first,
                    const Calibration& second) {
    MatchResult r;
    r.first_error_deg = angular_distance_deg(sample.first, first.reference.first);
    r.second_error_deg = angular_distance_deg(sample.second, first.reference.second);
    const bool first_match =
        r.first_error_deg <= first.first_tolerance_deg &&
        r.second_error_deg <= first.second_tolerance_deg;

    const double f2 = angular_distance_deg(sample.first, second.reference.first);
    const double s2 = angular_distance_deg(sample.second, second.reference.second);
    const bool second_match =
        f2 <= second.first_tolerance_deg && s2 <= second.second_tolerance_deg;

    if (first_match && second_match) r.match = Match::ambiguous;
    else if (first_match) r.match = Match::first;
    else if (second_match) r.match = Match::second;
    else r.match = Match::no_match;
    return r;
}

StableClassifier::StableClassifier(Calibration first, Calibration second,
                                   unsigned confirmations)
    : first_(std::move(first)), second_(std::move(second)),
      confirmations_(std::max(1u, confirmations)) {}

Match StableClassifier::update(const Signature& sample) {
    const Match candidate = compare(sample, first_, second_).match;
    // Unknown/ambiguous readings do not force a mode change. Keep the last
    // confirmed state, as required for gaps between calibrated postures.
    if (candidate == Match::no_match || candidate == Match::ambiguous) {
        pending_ = Match::no_match;
        pending_count_ = 0;
        return current_;
    }
    if (candidate == current_) {
        pending_ = candidate;
        pending_count_ = 0;
        return current_;
    }
    if (candidate != pending_) {
        pending_ = candidate;
        pending_count_ = 1;
    } else {
        ++pending_count_;
    }
    if (pending_count_ >= confirmations_) {
        current_ = candidate;
        pending_count_ = 0;
    }
    return current_;
}

void StableClassifier::reset() {
    pending_count_ = 0;
    current_ = Match::no_match;
    pending_ = Match::no_match;
}
} // namespace mpmd
