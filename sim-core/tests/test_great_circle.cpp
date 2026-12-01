#include "genesis_sim/great_circle.h"

#include <cmath>
#include <cstdio>

#include "check.h"

using genesis_sim::LoopTracker;
using genesis_sim::Vec3;
using genesis_sim::great_circle_heading;

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kRadiusM = 10000.0;

double dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

double length(const Vec3& v) {
    return std::sqrt(dot(v, v));
}

Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Vec3 scaled(const Vec3& v, double factor) {
    return Vec3{v.x * factor, v.y * factor, v.z * factor};
}

Vec3 normalized(const Vec3& v) {
    return scaled(v, 1.0 / length(v));
}

// Point on the great circle spanned by the orthonormal pair (first, second).
Vec3 on_circle(const Vec3& first, const Vec3& second, double angle) {
    return Vec3{kRadiusM * (first.x * std::cos(angle) + second.x * std::sin(angle)),
                kRadiusM * (first.y * std::cos(angle) + second.y * std::sin(angle)),
                kRadiusM * (first.z * std::cos(angle) + second.z * std::sin(angle))};
}

// Observes a walker taking `step_rad` steps along the circle from
// `start_angle` until it has swept `total_rad`.
void walk(LoopTracker& tracker, const Vec3& first, const Vec3& second, double start_angle,
          double total_rad, double step_rad) {
    const int steps = static_cast<int>(std::ceil(total_rad / step_rad));
    for (int step = 0; step <= steps; ++step) {
        tracker.observe(on_circle(first, second, start_angle + step * step_rad));
    }
}

constexpr double kDegrees = kPi / 180.0;

void test_heading_is_a_unit_tangent_to_the_sphere() {
    const Vec3 normals[] = {{0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}, normalized(Vec3{1.0, 2.0, 3.0})};
    const double gains[] = {0.0, 1.0, 5.0};
    for (const Vec3& normal : normals) {
        for (int index = 0; index < 400; ++index) {
            const double z = 1.0 - 2.0 * (index + 0.5) / 400;
            const double ring = std::sqrt(1.0 - z * z);
            const double angle = 2.399963 * index;
            const Vec3 position = scaled(Vec3{ring * std::cos(angle), ring * std::sin(angle), z}, kRadiusM);
            for (const double gain : gains) {
                const Vec3 heading = great_circle_heading(normal, position, gain);
                if (length(cross(normal, position)) < 1e-6 * kRadiusM) {
                    continue;  // too close to the route's own pole
                }
                CHECK_NEAR(length(heading), 1.0, 1e-12);
                CHECK_NEAR(dot(heading, normalized(position)), 0.0, 1e-12);
            }
        }
    }
}

void test_heading_without_correction_follows_the_route_direction() {
    const Vec3 normal{0.0, 1.0, 0.0};
    const Vec3 position{kRadiusM, 0.0, 0.0};
    const Vec3 heading = great_circle_heading(normal, position, 0.0);
    // normal x position = (0, 1, 0) x (R, 0, 0) = (0, 0, -R).
    CHECK_NEAR(heading.x, 0.0, 1e-15);
    CHECK_NEAR(heading.y, 0.0, 1e-15);
    CHECK_NEAR(heading.z, -1.0, 1e-15);
}

void test_heading_integrates_a_full_meridian_through_both_poles() {
    const Vec3 normal{0.0, 1.0, 0.0};
    const int steps = 12566;
    const double step_m = 2.0 * kPi * kRadiusM / steps;  // about 5 m, an exact lap
    const Vec3 start{kRadiusM, 0.0, 0.0};
    Vec3 position = start;
    double highest_z = 0.0;
    double lowest_z = 0.0;
    for (int step = 0; step < steps; ++step) {
        const Vec3 heading = great_circle_heading(normal, position, 0.5);
        const Vec3 stepped{position.x + heading.x * step_m, position.y + heading.y * step_m,
                           position.z + heading.z * step_m};
        position = scaled(stepped, kRadiusM / length(stepped));
        highest_z = std::fmax(highest_z, position.z);
        lowest_z = std::fmin(lowest_z, position.z);
    }
    // Back at the start (to within Euler step drift), having touched both poles.
    CHECK(length(Vec3{position.x - start.x, position.y - start.y, position.z - start.z}) < 0.1);
    CHECK(highest_z > kRadiusM * 0.99999);
    CHECK(lowest_z < -kRadiusM * 0.99999);
    CHECK(std::fabs(position.y) < 1e-6);
}

void test_heading_correction_pulls_an_off_plane_position_back() {
    const Vec3 normal{0.0, 1.0, 0.0};
    const double offset_angle = 10.0 * kDegrees;
    const Vec3 position{kRadiusM * std::cos(offset_angle), kRadiusM * std::sin(offset_angle), 0.0};

    // Without correction the heading stays in the plane through the position.
    CHECK_NEAR(dot(great_circle_heading(normal, position, 0.0), normal), 0.0, 1e-12);
    // With correction it leans toward the plane, i.e. against the normal here.
    CHECK(dot(great_circle_heading(normal, position, 1.0), normal) < -0.01);
    const Vec3 below{position.x, -position.y, position.z};
    CHECK(dot(great_circle_heading(normal, below, 1.0), normal) > 0.01);

    // Walking one lap with correction shrinks the offset to almost nothing.
    const double step_m = 5.0;
    const int steps = static_cast<int>(std::lround(2.0 * kPi * kRadiusM / step_m));
    Vec3 walker = position;
    for (int step = 0; step < steps; ++step) {
        const Vec3 heading = great_circle_heading(normal, walker, 1.0);
        const Vec3 stepped{walker.x + heading.x * step_m, walker.y + heading.y * step_m,
                           walker.z + heading.z * step_m};
        walker = scaled(stepped, kRadiusM / length(stepped));
    }
    CHECK(std::fabs(walker.y) < 0.05 * std::fabs(position.y));
}

void test_heading_is_zero_when_the_route_has_no_direction() {
    const Vec3 normal{0.0, 0.0, 1.0};
    const Vec3 zero_cases[] = {
        great_circle_heading(normal, Vec3{0.0, 0.0, 0.0}, 1.0),
        great_circle_heading(normal, Vec3{0.0, 0.0, kRadiusM}, 1.0),
        great_circle_heading(normal, Vec3{0.0, 0.0, -kRadiusM}, 1.0),
        great_circle_heading(Vec3{0.0, 0.0, 0.0}, Vec3{kRadiusM, 0.0, 0.0}, 1.0),
    };
    for (const Vec3& heading : zero_cases) {
        CHECK(heading.x == 0.0 && heading.y == 0.0 && heading.z == 0.0);
    }
}

void test_tracker_starts_empty() {
    const LoopTracker tracker(Vec3{0.0, 1.0, 0.0}, 0.02);
    CHECK(tracker.travelled_radians() == 0.0);
    CHECK(tracker.seam_crossings() == 0);
    CHECK(tracker.distinct_faces_visited() == 0);
    CHECK(!tracker.visited_north_pole());
    CHECK(!tracker.visited_south_pole());
    CHECK(tracker.max_off_route_radians() == 0.0);
    CHECK(!tracker.loop_complete());
}

void test_tracker_completes_a_meridian_loop_through_both_poles() {
    const Vec3 first{1.0, 0.0, 0.0};
    const Vec3 second{0.0, 0.0, 1.0};
    const double start_angles[] = {0.0, 20.0 * kDegrees, 133.0 * kDegrees};
    for (const double start_angle : start_angles) {
        LoopTracker tracker(Vec3{0.0, 1.0, 0.0}, 1.0 * kDegrees);
        walk(tracker, first, second, start_angle, 2.0 * kPi + 0.01, 0.5 * kDegrees);
        CHECK(tracker.travelled_radians() >= 2.0 * kPi);
        CHECK(tracker.visited_north_pole());
        CHECK(tracker.visited_south_pole());
        CHECK(tracker.seam_crossings() >= 4);
        CHECK(tracker.distinct_faces_visited() >= 4);
        CHECK(tracker.max_off_route_radians() < 1e-9);
        CHECK(tracker.loop_complete());
    }
}

void test_tracker_counts_a_loop_walked_in_the_opposite_direction() {
    const Vec3 first{1.0, 0.0, 0.0};
    const Vec3 second{0.0, 0.0, 1.0};
    LoopTracker tracker(Vec3{0.0, 1.0, 0.0}, 1.0 * kDegrees);
    walk(tracker, first, second, 0.0, -(2.0 * kPi + 0.01), -0.5 * kDegrees);
    CHECK(tracker.travelled_radians() >= 2.0 * kPi);
    CHECK(tracker.loop_complete());
}

void test_tracker_half_loop_does_not_complete() {
    LoopTracker tracker(Vec3{0.0, 1.0, 0.0}, 1.0 * kDegrees);
    walk(tracker, Vec3{1.0, 0.0, 0.0}, Vec3{0.0, 0.0, 1.0}, 0.0, kPi, 0.5 * kDegrees);
    CHECK_NEAR(tracker.travelled_radians(), kPi, 0.02);
    CHECK(tracker.visited_north_pole());
    CHECK(!tracker.visited_south_pole());
    CHECK(!tracker.loop_complete());
}

void test_tracker_loop_that_skips_a_pole_does_not_complete() {
    // A great circle tilted 20 degrees off the meridian plane never gets closer
    // than 20 degrees to either pole.
    const double tilt = 20.0 * kDegrees;
    const Vec3 tilted_normal{0.0, std::cos(tilt), std::sin(tilt)};
    const Vec3 first{1.0, 0.0, 0.0};
    const Vec3 second = cross(tilted_normal, first);

    LoopTracker tracker(tilted_normal, 1.0 * kDegrees);
    walk(tracker, first, second, 0.0, 2.0 * kPi + 0.01, 0.5 * kDegrees);
    CHECK(tracker.travelled_radians() >= 2.0 * kPi);
    CHECK(!tracker.visited_north_pole());
    CHECK(!tracker.visited_south_pole());
    CHECK(!tracker.loop_complete());

    // The same walker judged against the meridian route has strayed 20 degrees.
    LoopTracker meridian_tracker(Vec3{0.0, 1.0, 0.0}, 1.0 * kDegrees);
    walk(meridian_tracker, first, second, 0.0, 2.0 * kPi + 0.01, 0.5 * kDegrees);
    CHECK_NEAR(meridian_tracker.max_off_route_radians(), tilt, 0.01);
}

void test_tracker_pole_tolerance_decides_whether_a_pass_counts() {
    // A circle tilted 3 degrees passes 3 degrees from each pole.
    const double tilt = 3.0 * kDegrees;
    const Vec3 tilted_normal{0.0, std::cos(tilt), std::sin(tilt)};
    const Vec3 first{1.0, 0.0, 0.0};
    const Vec3 second = cross(tilted_normal, first);

    LoopTracker strict(tilted_normal, 1.0 * kDegrees);
    walk(strict, first, second, 0.0, 2.0 * kPi + 0.01, 0.25 * kDegrees);
    CHECK(!strict.visited_north_pole() && !strict.visited_south_pole());

    LoopTracker lenient(tilted_normal, 5.0 * kDegrees);
    walk(lenient, first, second, 0.0, 2.0 * kPi + 0.01, 0.25 * kDegrees);
    CHECK(lenient.visited_north_pole() && lenient.visited_south_pole());
}

void test_tracker_completes_a_route_along_cube_edges_and_corners() {
    // Longitude 45 degrees: the equator crossing sits on a cube edge and the
    // route runs through the cube corners on the way over the poles.
    const double longitude = 45.0 * kDegrees;
    const Vec3 normal{-std::sin(longitude), std::cos(longitude), 0.0};
    const Vec3 first{std::cos(longitude), std::sin(longitude), 0.0};
    const Vec3 second{0.0, 0.0, 1.0};

    LoopTracker tracker(normal, 1.0 * kDegrees);
    walk(tracker, first, second, 0.0, 2.0 * kPi + 0.01, 0.5 * kDegrees);
    CHECK(tracker.travelled_radians() >= 2.0 * kPi);
    CHECK(tracker.visited_north_pole());
    CHECK(tracker.visited_south_pole());
    CHECK(tracker.seam_crossings() >= 4);
    CHECK(tracker.max_off_route_radians() < 1e-9);
    CHECK(tracker.loop_complete());
}

void test_tracker_ignores_a_zero_position() {
    LoopTracker tracker(Vec3{0.0, 1.0, 0.0}, 0.02);
    tracker.observe(Vec3{0.0, 0.0, 0.0});
    CHECK(tracker.travelled_radians() == 0.0);
    CHECK(tracker.distinct_faces_visited() == 0);
    tracker.observe(Vec3{kRadiusM, 0.0, 0.0});
    tracker.observe(Vec3{0.0, 0.0, 0.0});
    tracker.observe(Vec3{kRadiusM, 0.0, 0.0});
    CHECK(tracker.seam_crossings() == 0);
    CHECK(tracker.distinct_faces_visited() == 1);
}

void test_tracker_waits_for_a_direction_in_the_route_plane() {
    // A first observation exactly on the route normal has no in-plane angle;
    // progress is measured from the first observation that does.
    LoopTracker tracker(Vec3{0.0, 1.0, 0.0}, 0.02);
    tracker.observe(Vec3{0.0, kRadiusM, 0.0});
    CHECK(tracker.travelled_radians() == 0.0);
    CHECK_NEAR(tracker.max_off_route_radians(), kPi / 2.0, 1e-12);
    walk(tracker, Vec3{1.0, 0.0, 0.0}, Vec3{0.0, 0.0, 1.0}, 0.0, kPi / 2.0, 0.5 * kDegrees);
    CHECK_NEAR(tracker.travelled_radians(), kPi / 2.0, 0.02);
}

}  // namespace

int main() {
    test_heading_is_a_unit_tangent_to_the_sphere();
    test_heading_without_correction_follows_the_route_direction();
    test_heading_integrates_a_full_meridian_through_both_poles();
    test_heading_correction_pulls_an_off_plane_position_back();
    test_heading_is_zero_when_the_route_has_no_direction();
    test_tracker_starts_empty();
    test_tracker_completes_a_meridian_loop_through_both_poles();
    test_tracker_counts_a_loop_walked_in_the_opposite_direction();
    test_tracker_half_loop_does_not_complete();
    test_tracker_loop_that_skips_a_pole_does_not_complete();
    test_tracker_pole_tolerance_decides_whether_a_pass_counts();
    test_tracker_completes_a_route_along_cube_edges_and_corners();
    test_tracker_ignores_a_zero_position();
    test_tracker_waits_for_a_direction_in_the_route_plane();
    std::printf("test_great_circle: all checks passed\n");
    return 0;
}
