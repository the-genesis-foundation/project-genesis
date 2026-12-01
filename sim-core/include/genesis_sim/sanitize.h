#pragma once

#include <bit>
#include <cstdint>
#include <limits>

#include "genesis_sim/generated/host_types.h"

namespace genesis_sim {

// Layer 0 stability clamps (docs/ARCHITECTURE_AND_PLAN.md, section 1.1).
// These are mathematical crash immunity, not gameplay limits: a NaN or an
// infinity entering the simulation is replaced by the nearest representable
// benign value instead of being allowed to poison a physics step.
//
// Classified by bit pattern rather than std::isnan / std::isinf: this header
// compiles under each includer's floating-point model, and fast math
// (-ffinite-math-only) lets GCC and Clang fold those calls to false.

[[nodiscard]] inline double sanitize_finite(double value) {
    constexpr std::uint64_t kSignMask = 0x8000000000000000ULL;
    constexpr std::uint64_t kExponentMask = 0x7FF0000000000000ULL;
    constexpr std::uint64_t kMantissaMask = 0x000FFFFFFFFFFFFFULL;
    const auto bits = std::bit_cast<std::uint64_t>(value);
    if ((bits & kExponentMask) != kExponentMask) {
        return value;
    }
    if ((bits & kMantissaMask) != 0) {
        return 0.0;
    }
    return (bits & kSignMask) != 0 ? -std::numeric_limits<double>::max()
                                   : std::numeric_limits<double>::max();
}

[[nodiscard]] inline genesis_sim::host::Vec3 sanitize_vec3(genesis_sim::host::Vec3 vector) {
    return genesis_sim::host::Vec3{
        sanitize_finite(vector.x),
        sanitize_finite(vector.y),
        sanitize_finite(vector.z),
    };
}

}  // namespace genesis_sim
