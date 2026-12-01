#pragma once

#include <cmath>
#include <limits>

#include "genesis_sim/generated/host_types.h"

namespace genesis_sim {

// Layer 0 stability clamps (docs/ARCHITECTURE_AND_PLAN.md, section 1.1).
// These are mathematical crash immunity, not gameplay limits: a NaN or an
// infinity entering the simulation is replaced by the nearest representable
// benign value instead of being allowed to poison a physics step.

[[nodiscard]] inline double sanitize_finite(double value) {
    if (std::isnan(value)) {
        return 0.0;
    }
    if (std::isinf(value)) {
        return value > 0 ? std::numeric_limits<double>::max() : -std::numeric_limits<double>::max();
    }
    return value;
}

[[nodiscard]] inline genesis_sim::host::Vec3 sanitize_vec3(genesis_sim::host::Vec3 vector) {
    return genesis_sim::host::Vec3{
        sanitize_finite(vector.x),
        sanitize_finite(vector.y),
        sanitize_finite(vector.z),
    };
}

}  // namespace genesis_sim
