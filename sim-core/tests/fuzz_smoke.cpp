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
#include <limits>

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

// Whole random bit patterns almost never land near the edges of the double
// range, where overflow lives, so a quarter of these draws are edge values.
double hostile_double(std::uint64_t& state) {
    constexpr double kEdgeValues[] = {
        std::numeric_limits<double>::max(),        -std::numeric_limits<double>::max(),
        std::numeric_limits<double>::min(),        -std::numeric_limits<double>::min(),
        std::numeric_limits<double>::denorm_min(), -std::numeric_limits<double>::denorm_min(),
        std::numeric_limits<double>::infinity(),   -std::numeric_limits<double>::infinity(),
        std::numeric_limits<double>::quiet_NaN(),  0.0,
        -0.0,                                      1.0,
    };
    const std::uint64_t draw = next_random(state);
    if (draw % 4 == 0) {
        return kEdgeValues[(draw >> 2) % (sizeof(kEdgeValues) / sizeof(kEdgeValues[0]))];
    }
    return bits_to_double(next_random(state));
}

genesis_sim::host::Vec3 sanitized_hostile_vec3(std::uint64_t& state) {
    const double x = hostile_double(state);
    const double y = hostile_double(state);
    const double z = hostile_double(state);
    return genesis_sim::sanitize_vec3({x, y, z});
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

        // Cube-sphere points from arbitrary face/parameter combinations, behind
        // the sanitizer as the contract requires, must stay finite and
        // unit-length.
        const auto face = static_cast<genesis_sim::CubeFace>(next_random(state) % 6);
        const double u = bits_to_double(next_random(state));
        const double v = bits_to_double(next_random(state));
        const genesis_sim::host::Vec3 point = genesis_sim::cube_sphere_point(
            face, genesis_sim::sanitize_finite(u), genesis_sim::sanitize_finite(v));
        CHECK(std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z));
        const double length_squared = point.x * point.x + point.y * point.y + point.z * point.z;
        CHECK_NEAR(length_squared, 1.0, 1e-6);

        // SDFs evaluated behind the sanitizer stay finite (the documented
        // contract: sanitize hostile inputs, then evaluate).
        const double distance = genesis_sim::sdf_smooth_blend(
            genesis_sim::sdf_sphere(clean_vec, genesis_sim::host::Vec3{1.0, 2.0, 3.0}, 4.0),
            genesis_sim::sdf_box(clean_vec, genesis_sim::host::Vec3{2.0, 3.0, 4.0}),
            1.0);
        CHECK(std::isfinite(distance));

        // Every parameter, not only the point, arrives sanitized but hostile.
        // The plane normal is a unit direction, as its contract requires.
        const genesis_sim::host::Vec3 edge_point = sanitized_hostile_vec3(state);
        const genesis_sim::host::Vec3 clean_center = sanitized_hostile_vec3(state);
        const genesis_sim::host::Vec3 clean_half_extents = sanitized_hostile_vec3(state);
        const double normal_u = genesis_sim::sanitize_finite(hostile_double(state));
        const double normal_v = genesis_sim::sanitize_finite(hostile_double(state));
        const genesis_sim::host::Vec3 unit_normal =
            genesis_sim::cube_sphere_point(face, normal_u, normal_v);
        const double clean_radius = genesis_sim::sanitize_finite(hostile_double(state));
        const double clean_offset = genesis_sim::sanitize_finite(hostile_double(state));
        const double clean_width = genesis_sim::sanitize_finite(hostile_double(state));

        const double sphere = genesis_sim::sdf_sphere(edge_point, clean_center, clean_radius);
        const double box = genesis_sim::sdf_box(edge_point, clean_half_extents);
        const double plane = genesis_sim::sdf_plane(edge_point, unit_normal, clean_offset);
        CHECK(std::isfinite(sphere) && std::isfinite(box) && std::isfinite(plane));
        const double composed = genesis_sim::sdf_smooth_blend(
            genesis_sim::sdf_subtract(genesis_sim::sdf_union(sphere, box), plane),
            genesis_sim::sdf_intersect(sphere, plane), clean_width);
        CHECK(std::isfinite(composed));
    }

    std::printf("fuzz_smoke: %llu hostile inputs, no violations\n",
                static_cast<unsigned long long>(kIterations));
    return 0;
}
