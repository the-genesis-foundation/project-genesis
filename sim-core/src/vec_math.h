#pragma once

// Internal shared math for sim-core translation units. Not part of the public
// include surface.

#include <algorithm>
#include <cmath>
#include <limits>

namespace genesis_sim::detail {

// Euclidean length of (a, b, c) that cannot overflow. Computing
// sqrt(a*a + b*b + c*c) directly overflows to +inf whenever any component is
// near the double range (a sanitized-but-huge position is enough), which then
// poisons every downstream signed distance. The max-component scaling used
// here keeps every intermediate within [0, 3]; the final multiply saturates at
// the largest finite double when the true length is not representable, which
// preserves ordering of distances and stays finite by construction.
[[nodiscard]] inline double safe_length(double a, double b, double c) {
    const double magnitude = std::max(std::max(std::fabs(a), std::fabs(b)), std::fabs(c));
    if (magnitude == 0.0) {
        return 0.0;
    }
    const double scaled = std::sqrt(
        (a / magnitude) * (a / magnitude) + (b / magnitude) * (b / magnitude) +
        (c / magnitude) * (c / magnitude));
    const double length = magnitude * scaled;
    if (!std::isfinite(length)) {
        return std::numeric_limits<double>::max();
    }
    return length;
}

// Clamps a result that overflowed past the double range back to the nearest
// finite value, the same rule sanitize_finite applies to infinities. Callers
// pass sums and differences of finite doubles, which can overflow to +/-inf
// but never produce NaN.
[[nodiscard]] inline double saturate(double value) {
    return std::clamp(value, -std::numeric_limits<double>::max(), std::numeric_limits<double>::max());
}

}  // namespace genesis_sim::detail
