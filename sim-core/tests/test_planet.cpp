#include "genesis_sim/planet.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "check.h"

using genesis_sim::CubeFace;
using genesis_sim::FaceCoord;
using genesis_sim::TerrainParams;
using genesis_sim::Vec3;
using genesis_sim::cube_sphere_point;
using genesis_sim::direction_to_face_coord;
using genesis_sim::radial_gravity;
using genesis_sim::surface_point;
using genesis_sim::terrain_height;

namespace {

constexpr double kPi = 3.14159265358979323846;

constexpr TerrainParams kPhase0Terrain{10000.0, 40.0, 2000.0, 5, 0x5EEDu};

double length(const Vec3& v) {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

double distance_between(const Vec3& a, const Vec3& b) {
    return length(Vec3{a.x - b.x, a.y - b.y, a.z - b.z});
}

Vec3 normalized(const Vec3& v) {
    const double inverse_length = 1.0 / length(v);
    return Vec3{v.x * inverse_length, v.y * inverse_length, v.z * inverse_length};
}

Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

bool bits_equal_double(double a, double b) {
    return std::memcmp(&a, &b, sizeof(double)) == 0;
}

bool bits_equal(const Vec3& a, const Vec3& b) {
    return std::memcmp(&a, &b, sizeof(Vec3)) == 0;
}

// Fibonacci sphere: a deterministic, near-uniform direction sample.
Vec3 fibonacci_direction(int index, int count) {
    const double golden_angle = kPi * (3.0 - std::sqrt(5.0));
    const double z = 1.0 - 2.0 * (index + 0.5) / count;
    const double ring = std::sqrt(1.0 - z * z);
    const double angle = golden_angle * index;
    return Vec3{ring * std::cos(angle), ring * std::sin(angle), z};
}

// Unit vector perpendicular to `direction`.
Vec3 tangent_of(const Vec3& direction) {
    const Vec3 helper = std::fabs(direction.z) < 0.9 ? Vec3{0.0, 0.0, 1.0} : Vec3{1.0, 0.0, 0.0};
    return normalized(cross(direction, helper));
}

// Slope of the terrain between a direction and the direction `step_m` of arc
// away along `heading`, as rise over the horizontal run.
double slope_between(const TerrainParams& params, const Vec3& direction, const Vec3& heading,
                     double step_m) {
    const double angle = step_m / params.radius_m;
    const Vec3 moved = normalized(Vec3{direction.x * std::cos(angle) + heading.x * std::sin(angle),
                                       direction.y * std::cos(angle) + heading.y * std::sin(angle),
                                       direction.z * std::cos(angle) + heading.z * std::sin(angle)});
    const double rise = terrain_height(params, moved) - terrain_height(params, direction);
    return std::fabs(rise) / step_m;
}

void test_direction_to_face_coord_round_trips_cube_sphere_point() {
    for (std::uint8_t face_index = 0; face_index < 6; ++face_index) {
        const CubeFace face = static_cast<CubeFace>(face_index);
        for (int u_step = -20; u_step <= 20; ++u_step) {
            for (int v_step = -20; v_step <= 20; ++v_step) {
                const double u = u_step / 20.0;
                const double v = v_step / 20.0;
                const Vec3 direction = cube_sphere_point(face, u, v);
                const FaceCoord coord = direction_to_face_coord(direction);
                const Vec3 mapped_back = cube_sphere_point(coord.face, coord.u, coord.v);
                CHECK(distance_between(mapped_back, direction) < 1e-12);
                CHECK(coord.u >= -1.0 && coord.u <= 1.0);
                CHECK(coord.v >= -1.0 && coord.v <= 1.0);
                // Away from edges the dominant face is the original face.
                if (std::fabs(u) < 1.0 && std::fabs(v) < 1.0) {
                    CHECK(coord.face == face);
                    CHECK_NEAR(coord.u, u, 1e-12);
                    CHECK_NEAR(coord.v, v, 1e-12);
                }
            }
        }
    }
}

void test_direction_to_face_coord_maps_edges_and_corners_back_to_the_input() {
    const double values[] = {-1.0, 0.0, 1.0};
    for (const double x : values) {
        for (const double y : values) {
            for (const double z : values) {
                if (x == 0.0 && y == 0.0 && z == 0.0) {
                    continue;
                }
                const Vec3 direction = normalized(Vec3{x, y, z});
                const FaceCoord coord = direction_to_face_coord(direction);
                const Vec3 mapped_back = cube_sphere_point(coord.face, coord.u, coord.v);
                CHECK(distance_between(mapped_back, direction) < 1e-12);
            }
        }
    }
}

void test_direction_to_face_coord_ties_pick_x_then_y_then_z() {
    CHECK(direction_to_face_coord(Vec3{1.0, 1.0, 0.0}).face == CubeFace::PositiveX);
    CHECK(direction_to_face_coord(Vec3{-1.0, -1.0, 0.0}).face == CubeFace::NegativeX);
    CHECK(direction_to_face_coord(Vec3{0.0, 1.0, 1.0}).face == CubeFace::PositiveY);
    CHECK(direction_to_face_coord(Vec3{1.0, 1.0, 1.0}).face == CubeFace::PositiveX);
}

void test_direction_to_face_coord_ignores_vector_magnitude() {
    const Vec3 direction = normalized(Vec3{0.3, -0.5, 0.8});
    const FaceCoord unit = direction_to_face_coord(direction);
    const double scales[] = {1e-300, 1e-10, 3.0, 1e10, 1e300};
    for (const double scale : scales) {
        const FaceCoord scaled = direction_to_face_coord(
            Vec3{direction.x * scale, direction.y * scale, direction.z * scale});
        CHECK(scaled.face == unit.face);
        CHECK_NEAR(scaled.u, unit.u, 1e-12);
        CHECK_NEAR(scaled.v, unit.v, 1e-12);
    }
}

void test_direction_to_face_coord_zero_vector_returns_documented_value() {
    const FaceCoord coord = direction_to_face_coord(Vec3{0.0, 0.0, 0.0});
    CHECK(coord.face == CubeFace::PositiveZ);
    CHECK(coord.u == 0.0);
    CHECK(coord.v == 0.0);
}

void test_terrain_height_is_deterministic() {
    for (int index = 0; index < 2000; ++index) {
        const Vec3 direction = fibonacci_direction(index, 2000);
        CHECK(bits_equal_double(terrain_height(kPhase0Terrain, direction),
                                terrain_height(kPhase0Terrain, direction)));
    }
}

void test_terrain_height_stays_within_amplitude_and_uses_most_of_it() {
    double lowest = 0.0;
    double highest = 0.0;
    for (int index = 0; index < 20000; ++index) {
        const double height = terrain_height(kPhase0Terrain, fibonacci_direction(index, 20000));
        CHECK(std::isfinite(height));
        CHECK(height >= -kPhase0Terrain.amplitude_m && height <= kPhase0Terrain.amplitude_m);
        lowest = std::fmin(lowest, height);
        highest = std::fmax(highest, height);
    }
    // The terrain is not flat: the sample spans a meaningful part of the range.
    CHECK(highest > 0.25 * kPhase0Terrain.amplitude_m);
    CHECK(lowest < -0.25 * kPhase0Terrain.amplitude_m);
}

void test_terrain_height_changes_with_seed() {
    TerrainParams other = kPhase0Terrain;
    other.seed = kPhase0Terrain.seed + 1;
    int differing = 0;
    for (int index = 0; index < 200; ++index) {
        const Vec3 direction = fibonacci_direction(index, 200);
        if (terrain_height(kPhase0Terrain, direction) != terrain_height(other, direction)) {
            ++differing;
        }
    }
    CHECK(differing > 190);
}

void test_terrain_height_without_octaves_is_flat() {
    TerrainParams flat = kPhase0Terrain;
    flat.octaves = 0;
    CHECK(terrain_height(flat, Vec3{0.0, 0.0, 1.0}) == 0.0);
}

void test_terrain_height_matches_across_a_shared_cube_edge() {
    for (int step = -10; step <= 10; ++step) {
        const double t = step / 10.0;
        // +Z u=+1 edge == +X u=-1 edge: bit-identical inputs, bit-identical heights.
        const Vec3 from_z = cube_sphere_point(CubeFace::PositiveZ, 1.0, t);
        const Vec3 from_x = cube_sphere_point(CubeFace::PositiveX, -1.0, t);
        CHECK(bits_equal(from_z, from_x));
        CHECK(bits_equal_double(terrain_height(kPhase0Terrain, from_z),
                                terrain_height(kPhase0Terrain, from_x)));
        CHECK(bits_equal(surface_point(kPhase0Terrain, from_z), surface_point(kPhase0Terrain, from_x)));
    }
}

void test_surface_point_sits_at_radius_plus_height() {
    for (int index = 0; index < 500; ++index) {
        const Vec3 direction = fibonacci_direction(index, 500);
        const Vec3 point = surface_point(kPhase0Terrain, direction);
        CHECK_NEAR(length(point), kPhase0Terrain.radius_m + terrain_height(kPhase0Terrain, direction), 1e-9);
        CHECK(distance_between(normalized(point), direction) < 1e-12);
    }
}

void test_terrain_is_walkable_everywhere_on_the_planet() {
    // README Phase 0: a character must be able to walk the whole planet, so no
    // slope between samples about 5 m apart may reach 40 degrees.
    const double maximum_slope = std::tan(40.0 * kPi / 180.0);
    double steepest = 0.0;
    for (int index = 0; index < 20000; ++index) {
        const Vec3 direction = fibonacci_direction(index, 20000);
        const Vec3 first = tangent_of(direction);
        const Vec3 second = cross(direction, first);
        steepest = std::fmax(steepest, slope_between(kPhase0Terrain, direction, first, 5.0));
        steepest = std::fmax(steepest, slope_between(kPhase0Terrain, direction, second, 5.0));
    }
    std::printf("steepest sampled slope: %.4f (limit %.4f)\n", steepest, maximum_slope);
    CHECK(steepest < maximum_slope);
}

void test_terrain_is_walkable_along_both_test_routes() {
    const double maximum_slope = std::tan(40.0 * kPi / 180.0);
    // Meridian through both poles (longitude 0) and the 45 degree longitude
    // route that runs along cube edges and corners; heading is the direction
    // of travel.
    const double route_longitudes[] = {0.0, kPi / 4.0};
    for (const double longitude : route_longitudes) {
        const Vec3 equator{std::cos(longitude), std::sin(longitude), 0.0};
        const Vec3 pole{0.0, 0.0, 1.0};
        const int samples = 4000;
        for (int index = 0; index < samples; ++index) {
            const double angle = 2.0 * kPi * index / samples;
            const Vec3 direction{equator.x * std::cos(angle) + pole.x * std::sin(angle),
                                 equator.y * std::cos(angle) + pole.y * std::sin(angle),
                                 equator.z * std::cos(angle) + pole.z * std::sin(angle)};
            const Vec3 heading{-equator.x * std::sin(angle) + pole.x * std::cos(angle),
                               -equator.y * std::sin(angle) + pole.y * std::cos(angle),
                               -equator.z * std::sin(angle) + pole.z * std::cos(angle)};
            CHECK(slope_between(kPhase0Terrain, direction, heading, 5.0) < maximum_slope);
        }
    }
}

void test_radial_gravity_points_at_the_center_with_the_given_magnitude() {
    const Vec3 center{100.0, -200.0, 50.0};
    for (int index = 0; index < 200; ++index) {
        const Vec3 direction = fibonacci_direction(index, 200);
        const double distance = 1.0 + 100.0 * index;
        const Vec3 position{center.x + direction.x * distance, center.y + direction.y * distance,
                            center.z + direction.z * distance};
        const Vec3 gravity = radial_gravity(position, center, 9.81);
        CHECK_NEAR(length(gravity), 9.81, 1e-12);
        CHECK_NEAR(gravity.x, -direction.x * 9.81, 1e-12);
        CHECK_NEAR(gravity.y, -direction.y * 9.81, 1e-12);
        CHECK_NEAR(gravity.z, -direction.z * 9.81, 1e-12);
    }
}

void test_radial_gravity_is_zero_at_the_center() {
    const Vec3 center{3.0, 4.0, 5.0};
    const Vec3 gravity = radial_gravity(center, center, 9.81);
    CHECK(gravity.x == 0.0 && gravity.y == 0.0 && gravity.z == 0.0);
}

}  // namespace

int main() {
    test_direction_to_face_coord_round_trips_cube_sphere_point();
    test_direction_to_face_coord_maps_edges_and_corners_back_to_the_input();
    test_direction_to_face_coord_ties_pick_x_then_y_then_z();
    test_direction_to_face_coord_ignores_vector_magnitude();
    test_direction_to_face_coord_zero_vector_returns_documented_value();
    test_terrain_height_is_deterministic();
    test_terrain_height_stays_within_amplitude_and_uses_most_of_it();
    test_terrain_height_changes_with_seed();
    test_terrain_height_without_octaves_is_flat();
    test_terrain_height_matches_across_a_shared_cube_edge();
    test_surface_point_sits_at_radius_plus_height();
    test_terrain_is_walkable_everywhere_on_the_planet();
    test_terrain_is_walkable_along_both_test_routes();
    test_radial_gravity_points_at_the_center_with_the_given_magnitude();
    test_radial_gravity_is_zero_at_the_center();
    std::printf("test_planet: all checks passed\n");
    return 0;
}
