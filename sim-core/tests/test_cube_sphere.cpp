#include "genesis_sim/cube_sphere.h"

#include <cmath>
#include <cstring>

#include "check.h"

using genesis_sim::CubeFace;
using genesis_sim::cube_sphere_point;
using Vec3 = genesis_sim::host::Vec3;

namespace {

double length(const Vec3& v) {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

bool bit_equal(const Vec3& a, const Vec3& b) {
    return std::memcmp(&a, &b, sizeof(Vec3)) == 0;
}

void test_unit_length_on_a_dense_grid() {
    for (std::uint8_t face_index = 0; face_index < 6; ++face_index) {
        const CubeFace face = static_cast<CubeFace>(face_index);
        for (int u_step = -10; u_step <= 10; ++u_step) {
            for (int v_step = -10; v_step <= 10; ++v_step) {
                const Vec3 point = cube_sphere_point(face, u_step / 10.0, v_step / 10.0);
                CHECK_NEAR(length(point), 1.0, 1e-12);
                CHECK(std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z));
            }
        }
    }
}

void test_corners_and_centers() {
    const double inverse_sqrt3 = 1.0 / std::sqrt(3.0);
    const Vec3 front_top_right = cube_sphere_point(CubeFace::PositiveZ, 1.0, 1.0);
    CHECK_NEAR(front_top_right.x, inverse_sqrt3, 1e-15);
    CHECK_NEAR(front_top_right.y, inverse_sqrt3, 1e-15);
    CHECK_NEAR(front_top_right.z, inverse_sqrt3, 1e-15);

    // On the -Z face, u runs toward -x while v still runs toward +y, so the
    // all-negative corner sits at (u=+1, v=-1).
    const Vec3 back_negative_octant = cube_sphere_point(CubeFace::NegativeZ, 1.0, -1.0);
    CHECK_NEAR(back_negative_octant.x, -inverse_sqrt3, 1e-15);
    CHECK_NEAR(back_negative_octant.y, -inverse_sqrt3, 1e-15);
    CHECK_NEAR(back_negative_octant.z, -inverse_sqrt3, 1e-15);

    // The center of each face is exactly its outward normal direction.
    const Vec3 top_center = cube_sphere_point(CubeFace::PositiveY, 0.0, 0.0);
    CHECK(top_center.x == 0.0 && top_center.z == 0.0);
    CHECK(top_center.y == 1.0);
}

void test_shared_edges_are_continuous() {
    // Face bases are chosen so neighbouring faces agree on shared edges.
    for (int step = -10; step <= 10; ++step) {
        const double t = step / 10.0;
        // +Z u=+1 edge == +X u=-1 edge.
        CHECK(bit_equal(cube_sphere_point(CubeFace::PositiveZ, 1.0, t),
                        cube_sphere_point(CubeFace::PositiveX, -1.0, t)));
        // +Z v=+1 edge == +Y v=-1 edge.
        CHECK(bit_equal(cube_sphere_point(CubeFace::PositiveZ, t, 1.0),
                        cube_sphere_point(CubeFace::PositiveY, t, -1.0)));
        // -Z u=-1 edge == +X u=+1 edge.
        CHECK(bit_equal(cube_sphere_point(CubeFace::NegativeZ, -1.0, t),
                        cube_sphere_point(CubeFace::PositiveX, 1.0, t)));
        // -Z v=+1 edge == +Y v=+1 edge, with the u parameter flipped because
        // the two faces traverse that shared edge in opposite directions.
        CHECK(bit_equal(cube_sphere_point(CubeFace::NegativeZ, t, 1.0),
                        cube_sphere_point(CubeFace::PositiveY, -t, 1.0)));
    }
}

void test_determinism() {
    // Same inputs, bitwise-identical outputs: the fixture-hashing discipline
    // from README section 8 starts here.
    for (int step = -5; step <= 5; ++step) {
        const double u = step / 5.0;
        for (int inner = -5; inner <= 5; ++inner) {
            const double v = inner / 5.0;
            CHECK(bit_equal(cube_sphere_point(CubeFace::NegativeX, u, v),
                            cube_sphere_point(CubeFace::NegativeX, u, v)));
        }
    }
}

}  // namespace

int main() {
    test_unit_length_on_a_dense_grid();
    test_corners_and_centers();
    test_shared_edges_are_continuous();
    test_determinism();
    std::printf("test_cube_sphere: all checks passed\n");
    return 0;
}
