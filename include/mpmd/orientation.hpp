#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace mpmd {
struct Vec3 {
    double x{}, y{}, z{};
    double norm() const;
    std::optional<Vec3> normalized() const;
};
double angular_distance_deg(const Vec3& a, const Vec3& b);

struct Signature {
    Vec3 first;
    Vec3 second;
};
struct Calibration {
    std::string name;
    Signature reference;
    double first_tolerance_deg{12.0};
    double second_tolerance_deg{12.0};
};
enum class Match { no_match, first, second, ambiguous };
struct MatchResult {
    Match match{Match::no_match};
    double first_error_deg{};
    double second_error_deg{};
};
MatchResult compare(const Signature& sample,
                    const Calibration& first,
                    const Calibration& second);

class StableClassifier {
public:
    StableClassifier(Calibration first, Calibration second,
                     unsigned confirmations = 3);
    Match update(const Signature& sample);
    Match current() const { return current_; }
    void reset();
private:
    Calibration first_;
    Calibration second_;
    unsigned confirmations_;
    unsigned pending_count_{0};
    Match current_{Match::no_match};
    Match pending_{Match::no_match};
};
} // namespace mpmd
