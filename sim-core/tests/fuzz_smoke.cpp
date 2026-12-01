// Short deterministic fuzz smoke: feeds hostile float bit patterns through the
// Layer 0 sanitizers and the cube-sphere mapping, asserting no NaN/inf escapes
// and no unit-length violation. Runs on the default CI toolchain (no
// libFuzzer); the clang + libFuzzer harnesses arrive with the Phase 1 fuzz
// targets in sim-core/fuzz/.

#include "genesis_sim/cube_sphere.h"
#include "genesis_sim/great_circle.h"
#include "genesis_sim/planet.h"
#include "genesis_sim/sanitize.h"
#include "genesis_sim/sdf.h"
#include "genesis_sim/terrain_chunks.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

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

// Uniform double in [-1, 1) built from the top 53 random bits.
double next_signed_unit(std::uint64_t& state) {
    return static_cast<double>(next_random(state) >> 11) * (2.0 / 9007199254740992.0) - 1.0;
}

bool is_finite_vec(const genesis_sim::host::Vec3& vector) {
    return std::isfinite(vector.x) && std::isfinite(vector.y) && std::isfinite(vector.z);
}

double vec_length(const genesis_sim::host::Vec3& vector) {
    return std::sqrt(vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
}

// Random unit vector, or zero in the vanishingly rare case the draw is the origin.
genesis_sim::host::Vec3 next_unit_vector(std::uint64_t& state) {
    const genesis_sim::host::Vec3 draw{next_signed_unit(state), next_signed_unit(state), next_signed_unit(state)};
    const double length = vec_length(draw);
    if (length == 0.0) {
        return genesis_sim::host::Vec3{0.0, 0.0, 0.0};
    }
    return genesis_sim::host::Vec3{draw.x / length, draw.y / length, draw.z / length};
}

// Sweeps the planet, chunk and great-circle entry points with deterministic
// pseudo-random finite inputs: outputs must stay finite and inside their
// documented ranges.
void fuzz_planet_entry_points(std::uint64_t& state) {
    const genesis_sim::TerrainParams terrain{10000.0, 40.0, 2000.0, 5, 0xF00Du};
    const genesis_sim::ChunkGrid grid(8);
    genesis_sim::LoopTracker tracker(genesis_sim::host::Vec3{0.0, 1.0, 0.0}, 0.05);

    for (int iteration = 0; iteration < 20000; ++iteration) {
        const genesis_sim::host::Vec3 direction = next_unit_vector(state);
        if (vec_length(direction) == 0.0) {
            continue;
        }

        const double height = genesis_sim::terrain_height(terrain, direction);
        CHECK(std::isfinite(height));
        CHECK(height >= -terrain.amplitude_m && height <= terrain.amplitude_m);
        CHECK(is_finite_vec(genesis_sim::surface_point(terrain, direction)));

        const genesis_sim::host::Vec3 position{direction.x * 1e4, direction.y * 1e4, direction.z * 1e4};
        const genesis_sim::host::Vec3 gravity =
            genesis_sim::radial_gravity(position, genesis_sim::host::Vec3{0.0, 0.0, 0.0}, 9.81);
        CHECK_NEAR(vec_length(gravity), 9.81, 1e-9);

        const genesis_sim::host::Vec3 normal = next_unit_vector(state);
        const genesis_sim::host::Vec3 heading =
            genesis_sim::great_circle_heading(normal, position, next_signed_unit(state) * 4.0);
        CHECK(is_finite_vec(heading));
        const double heading_length = vec_length(heading);
        CHECK(heading_length == 0.0 || std::fabs(heading_length - 1.0) < 1e-9);

        tracker.observe(position);
        CHECK(std::isfinite(tracker.travelled_radians()));
        CHECK(std::isfinite(tracker.max_off_route_radians()));

        if (iteration % 10 == 0) {
            const double max_angle = std::fabs(next_signed_unit(state)) * 3.5;
            const std::vector<genesis_sim::ChunkKey> chunks = grid.chunks_within(direction, max_angle);
            CHECK(chunks.size() <= 6 * 8 * 8);
        }
    }

    for (int iteration = 0; iteration < 300; ++iteration) {
        const genesis_sim::ChunkKey key{
            static_cast<genesis_sim::CubeFace>(next_random(state) % 6),
            static_cast<int>(next_random(state) % 4),
            static_cast<int>(next_random(state) % 4),
        };
        const genesis_sim::ChunkMesh mesh = genesis_sim::build_chunk_mesh(terrain, key, 4, 4);
        CHECK(mesh.positions.size() == 25);
        CHECK(mesh.triangles.size() == 2 * 4 * 4 * 3);
        for (const genesis_sim::host::Vec3& vertex : mesh.positions) {
            CHECK(is_finite_vec(vertex));
        }
        for (const std::uint32_t index : mesh.triangles) {
            CHECK(index < mesh.positions.size());
        }
    }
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

        // The face-coordinate inverse must stay finite and inside [-1, 1] for
        // any sanitized direction, including enormous and subnormal ones.
        const genesis_sim::FaceCoord face_coord = genesis_sim::direction_to_face_coord(clean_vec);
        CHECK(face_coord.u >= -1.0 && face_coord.u <= 1.0);
        CHECK(face_coord.v >= -1.0 && face_coord.v <= 1.0);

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

    fuzz_planet_entry_points(state);

    std::printf("fuzz_smoke: %llu hostile inputs, no violations\n",
                static_cast<unsigned long long>(kIterations));
    return 0;
}
