#include "genesis_sim/sanitize.h"

#include <cmath>
#include <limits>

#include "check.h"

using genesis_sim::host::Vec3;

namespace {

void test_nan_becomes_zero() {
    const double quiet_nan = std::numeric_limits<double>::quiet_NaN();
    CHECK(genesis_sim::sanitize_finite(quiet_nan) == 0.0);
    CHECK(genesis_sim::sanitize_finite(std::nan("1")) == 0.0);
}

void test_infinities_clamp_to_representable_bounds() {
    const double max_double = std::numeric_limits<double>::max();
    CHECK(genesis_sim::sanitize_finite(std::numeric_limits<double>::infinity()) == max_double);
    CHECK(genesis_sim::sanitize_finite(-std::numeric_limits<double>::infinity()) == -max_double);
}

void test_finite_values_pass_through() {
    CHECK(genesis_sim::sanitize_finite(-9.81) == -9.81);
    CHECK(genesis_sim::sanitize_finite(0.0) == 0.0);
    CHECK(genesis_sim::sanitize_finite(6.02214076e23) == 6.02214076e23);
}

void test_vec3_components_are_sanitized_independently() {
    const double quiet_nan = std::numeric_limits<double>::quiet_NaN();
    const double max_double = std::numeric_limits<double>::max();
    const Vec3 poisoned{quiet_nan, std::numeric_limits<double>::infinity(), -3.5};
    const Vec3 cleaned = genesis_sim::sanitize_vec3(poisoned);
    CHECK(cleaned.x == 0.0);
    CHECK(cleaned.y == max_double);
    CHECK(cleaned.z == -3.5);
}

}  // namespace

int main() {
    test_nan_becomes_zero();
    test_infinities_clamp_to_representable_bounds();
    test_finite_values_pass_through();
    test_vec3_components_are_sanitized_independently();
    std::printf("test_sanitize: all checks passed\n");
    return 0;
}
