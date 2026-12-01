#include "genesis_sim/sdf.h"

#include <cmath>
#include <limits>

#include "check.h"

using genesis_sim::host::Vec3;

namespace {

void test_sphere_distances() {
    const Vec3 origin{0.0, 0.0, 0.0};
    // Inside: negative by half the radius, not by the raw radius - signed
    // distance functions report distance to the surface.
    CHECK_NEAR(genesis_sim::sdf_sphere({0.0, 0.0, 0.0}, origin, 1.0), -1.0, 1e-15);
    // On the surface: exactly zero.
    CHECK_NEAR(genesis_sim::sdf_sphere({1.0, 0.0, 0.0}, origin, 1.0), 0.0, 1e-15);
    // Outside: distance along the radial direction.
    CHECK_NEAR(genesis_sim::sdf_sphere({2.0, 0.0, 0.0}, origin, 1.0), 1.0, 1e-15);
    // Off-center sphere.
    CHECK_NEAR(genesis_sim::sdf_sphere({3.0, 4.0, 0.0}, {0.0, 0.0, 0.0}, 5.0), 0.0, 1e-15);
    CHECK_NEAR(genesis_sim::sdf_sphere({4.0, 3.0, 0.0}, {0.0, 0.0, 0.0}, 1.0), 4.0, 1e-15);
}

void test_box_distances() {
    const Vec3 half{1.0, 2.0, 3.0};
    // Deep inside: bounded by the nearest wall.
    CHECK_NEAR(genesis_sim::sdf_box({0.0, 0.0, 0.0}, half), -1.0, 1e-15);
    // Just inside the x wall.
    CHECK_NEAR(genesis_sim::sdf_box({0.5, 0.0, 0.0}, half), -0.5, 1e-15);
    // Outside along one axis.
    CHECK_NEAR(genesis_sim::sdf_box({2.0, 0.0, 0.0}, half), 1.0, 1e-15);
    // Outside past a corner: Euclidean distance to the corner.
    CHECK_NEAR(genesis_sim::sdf_box({2.0, 3.0, 4.0}, half), std::sqrt(3.0), 1e-12);
}

void test_plane_distance() {
    const Vec3 up{0.0, 1.0, 0.0};
    CHECK_NEAR(genesis_sim::sdf_plane({0.0, 5.0, 0.0}, up, 0.0), 5.0, 1e-15);
    CHECK_NEAR(genesis_sim::sdf_plane({0.0, -2.0, 0.0}, up, 0.0), -2.0, 1e-15);
    // Plane offset above the origin: ground at y=3.
    CHECK_NEAR(genesis_sim::sdf_plane({7.0, 3.0, 1.0}, up, 3.0), 0.0, 1e-15);
}

void test_csg_combinators() {
    // Union keeps the closer surface (the smaller signed distance).
    CHECK(genesis_sim::sdf_union(-1.0, 5.0) == -1.0);
    CHECK(genesis_sim::sdf_union(3.0, 2.0) == 2.0);
    // Intersection keeps the farther surface.
    CHECK(genesis_sim::sdf_intersect(-1.0, 5.0) == 5.0);
    // Subtraction carves b out of a.
    CHECK(genesis_sim::sdf_subtract(-1.0, -4.0) == 4.0);
    CHECK(genesis_sim::sdf_subtract(-2.0, 3.0) == -2.0);
}

void test_smooth_blend_bounds() {
    // With zero blend width the smooth minimum is the plain minimum.
    CHECK_NEAR(genesis_sim::sdf_smooth_blend(-1.0, 5.0, 0.0), -1.0, 1e-15);
    // Equal inputs stay exact: a - k/4, the deepest point of the fillet.
    CHECK_NEAR(genesis_sim::sdf_smooth_blend(1.0, 1.0, 2.0), 0.5, 1e-15);
    // A point just outside both shapes where they meet lands inside the
    // blend: the fillet adds material along the seam instead of carving it.
    CHECK(genesis_sim::sdf_smooth_blend(0.1, 0.1, 1.0) < 0.0);
    // A smooth minimum never exceeds the plain minimum, and never undercuts
    // it by more than a quarter of the blend width.
    for (int step = -6; step <= 6; ++step) {
        const double a = step / 2.0;
        const double b = 3.0 - a;
        const double blended = genesis_sim::sdf_smooth_blend(a, b, 1.5);
        CHECK(blended <= std::min(a, b) + 1e-12);
        CHECK(blended >= std::min(a, b) - 1.5 / 4.0 - 1e-12);
    }
}

void test_extreme_inputs_stay_finite() {
    // Regression for the overflow the fuzz smoke caught: sanitized-but-huge
    // coordinates must produce finite, ordered distances, never inf/NaN.
    const double max_double = std::numeric_limits<double>::max();
    const Vec3 origin{0.0, 0.0, 0.0};

    CHECK(genesis_sim::sdf_sphere({max_double, 0.0, 0.0}, origin, 1.0) == max_double);
    CHECK(genesis_sim::sdf_sphere(origin, {max_double, 0.0, 0.0}, 1.0) == max_double);
    CHECK(genesis_sim::sdf_box({max_double, 0.0, 0.0}, {1.0, 2.0, 3.0}) == max_double);

    // The smooth blend of opposite extremes collapses to the plain minimum
    // (h clamps to 0) without ever touching 0 * inf.
    CHECK(genesis_sim::sdf_smooth_blend(max_double, -max_double, 1.0) == -max_double);
    CHECK(genesis_sim::sdf_smooth_blend(max_double, max_double, 1.0) == max_double);

    // Every parameter is sanitized-but-huge, not only the point: the plane's
    // dot product, a negative radius and a wide blend all exceed the double
    // range and must saturate instead of returning inf.
    const double inverse_sqrt2 = 1.0 / std::sqrt(2.0);
    CHECK(genesis_sim::sdf_plane({max_double, max_double, 0.0}, {inverse_sqrt2, inverse_sqrt2, 0.0}, 0.0) ==
          max_double);
    CHECK(genesis_sim::sdf_plane({0.0, max_double, 0.0}, {0.0, 1.0, 0.0}, -max_double) == max_double);
    CHECK(genesis_sim::sdf_plane({0.0, -max_double, 0.0}, {0.0, 1.0, 0.0}, max_double) == -max_double);
    CHECK(genesis_sim::sdf_sphere({max_double, 0.0, 0.0}, origin, -max_double) == max_double);
    CHECK(genesis_sim::sdf_smooth_blend(-max_double, -max_double, max_double) == -max_double);

    // A saturated distance composes: blending it never yields NaN.
    const double far_plane = genesis_sim::sdf_plane({0.0, max_double, 0.0}, {0.0, 1.0, 0.0}, -max_double);
    CHECK(genesis_sim::sdf_smooth_blend(far_plane, 1.0, 1.0) == 1.0);
}

void test_determinism() {
    // Same inputs, bitwise-identical outputs (README section 8 fixture rule).
    const Vec3 p{1.5, -2.5, 0.25};
    const double first = genesis_sim::sdf_box(p, {1.0, 2.0, 3.0});
    const double second = genesis_sim::sdf_box(p, {1.0, 2.0, 3.0});
    CHECK(first == second);
}

}  // namespace

int main() {
    test_sphere_distances();
    test_box_distances();
    test_plane_distance();
    test_csg_combinators();
    test_smooth_blend_bounds();
    test_extreme_inputs_stay_finite();
    test_determinism();
    std::printf("test_sdf: all checks passed\n");
    return 0;
}
