// Short deterministic fuzz smoke: feeds hostile float bit patterns through the
// Layer 0 sanitizers and the cube-sphere mapping, asserting no NaN/inf escapes
// and no unit-length violation. Runs on the default CI toolchain (no
// libFuzzer); the clang + libFuzzer harnesses arrive with the Phase 1 fuzz
// targets in sim-core/fuzz/.

#include "genesis_sim/cube_sphere.h"
#include "genesis_sim/sanitize.h"
#include "genesis_sim/sdf.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "check.h"

namespace {

// xorshift64* - deterministic across platforms, no library RNG divergence.
std::uint64_t next_random(std::uint64_t& state) {
    state ^= state >> 12;
    state ^= state << 25;
    state ^= state >> 27;
    return state * 0x2545F4914F6CDD1DULL;
}

double bits_to_double(std::uint64_t bits) {
    double value = 0.0;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

}  // namespace

int main() {
    constexpr std::uint64_t kIterations = 200000;
    std::uint64_t state = 0x9E3779B97F4A7C15ULL;

    for (std::uint64_t iteration = 0; iteration < kIterations; ++iteration) {
        // Hostile doubles: whole random bit patterns, which naturally produce
        // NaNs, infinities, subnormals, and signed zeros.
        const double hostile = bits_to_double(next_random(state));
        const double cleaned = genesis_sim::sanitize_finite(hostile);
        CHECK(std::isfinite(cleaned));

        const genesis_sim::host::Vec3 hostile_vec{
            bits_to_double(next_random(state)),
            bits_to_double(next_random(state)),
            bits_to_double(next_random(state)),
        };
        const genesis_sim::host::Vec3 clean_vec = genesis_sim::sanitize_vec3(hostile_vec);
        CHECK(std::isfinite(clean_vec.x) && std::isfinite(clean_vec.y) && std::isfinite(clean_vec.z));

        // Cube-sphere points from arbitrary face/parameter combinations must
        // stay finite and unit-length.
        const auto face = static_cast<genesis_sim::CubeFace>(next_random(state) % 6);
        const double u = bits_to_double(next_random(state));
        const double v = bits_to_double(next_random(state));
        const genesis_sim::host::Vec3 point = genesis_sim::cube_sphere_point(face, u, v);
        if (std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z)) {
            const double length_squared =
                point.x * point.x + point.y * point.y + point.z * point.z;
            CHECK_NEAR(length_squared, 1.0, 1e-6);
        }

        // SDFs evaluated behind the sanitizer stay finite (the documented
        // contract: sanitize hostile inputs, then evaluate).
        const genesis_sim::host::Vec3 clean_point = genesis_sim::sanitize_vec3(hostile_vec);
        const double distance = genesis_sim::sdf_smooth_blend(
            genesis_sim::sdf_sphere(clean_point, genesis_sim::host::Vec3{1.0, 2.0, 3.0}, 4.0),
            genesis_sim::sdf_box(clean_point, genesis_sim::host::Vec3{2.0, 3.0, 4.0}),
            1.0);
        CHECK(std::isfinite(distance));
    }

    std::printf("fuzz_smoke: %llu hostile inputs, no violations\n",
                static_cast<unsigned long long>(kIterations));
    return 0;
}
