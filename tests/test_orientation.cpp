#include "mpmd/orientation.hpp"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace mpmd;

int main() {
    const Vec3 a{0, -1, 0};
    const Vec3 b{0, 0, -1};
    assert(std::abs(angular_distance_deg(a, b) - 90.0) < 1e-8);

    Calibration laptop{"laptop", {{0.01, -0.96, -0.28}, {0.0, -0.015, 0.95}}, 8, 8};
    Calibration tablet{"tablet", {{0.0, 0.0, -1.0}, {0.0, -0.015, 0.95}}, 8, 8};

    auto r1 = compare({{0.01, -0.96, -0.28}, {0.0, -0.015, 0.95}}, laptop, tablet);
    assert(r1.match == Match::first);
    auto r2 = compare({{0.0, 0.0, -1.0}, {0.0, -0.015, 0.95}}, laptop, tablet);
    assert(r2.match == Match::second);

    StableClassifier classifier(laptop, tablet, 3);
    Signature tablet_sample{{0.0, 0.0, -1.0}, {0.0, -0.015, 0.95}};
    assert(classifier.update(tablet_sample) == Match::no_match);
    assert(classifier.update(tablet_sample) == Match::no_match);
    assert(classifier.update(tablet_sample) == Match::second);
    // An intermediate pose must not flip the confirmed state.
    Signature intermediate{{0.0, -0.7, -0.7}, {0.0, -0.015, 0.95}};
    assert(classifier.update(intermediate) == Match::second);

    std::cout << "orientation tests passed\n";
}
