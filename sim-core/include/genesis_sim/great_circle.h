#pragma once

#include "genesis_sim/cube_sphere.h"
#include "genesis_sim/generated/host_types.h"
#include "genesis_sim/planet.h"

namespace genesis_sim {

// Unit tangent heading for walking a great circle whose plane has unit normal
// `route_normal`. The direction of travel at `position` is
// route_normal x position, which circles counter-clockwise about the normal.
//
// A pull back toward the plane is blended in so that a walker pushed off the
// route converges onto it again:
//   heading = normalize(tangent - correction_gain * dot(p_hat, route_normal) * route_normal)
// projected onto the tangent plane at `position` and renormalized, where
// p_hat is `position` normalized. A gain of zero follows the circle through
// the current position; larger gains pull harder.
//
// The result is unit length and perpendicular to `position`. Returns
// {0, 0, 0} when `position` is zero or parallel to `route_normal`, where the
// route has no direction.
[[nodiscard]] Vec3 great_circle_heading(Vec3 route_normal, Vec3 position, double correction_gain);

// Tracks one walker's progress around a great circle, from positions relative
// to the planet center. The north pole is +Z and the south pole is -Z.
// `route_normal` must be unit length. Consecutive observations are expected to
// be less than half a turn apart on the route. A zero position carries no
// direction and is ignored.
class LoopTracker {
public:
    LoopTracker(Vec3 route_normal, double pole_tolerance_rad);

    void observe(Vec3 position);

    // Absolute net angle swept around the route normal since the first
    // observation that has a direction in the route plane, unwrapped across
    // the +-pi branch cut.
    [[nodiscard]] double travelled_radians() const;

    // Number of observations whose dominant cube face (direction_to_face_coord)
    // differs from the previous observation's.
    [[nodiscard]] int seam_crossings() const;

    [[nodiscard]] int distinct_faces_visited() const;

    // True once an observation's angle to +Z (or -Z) was at most the pole
    // tolerance.
    [[nodiscard]] bool visited_north_pole() const;
    [[nodiscard]] bool visited_south_pole() const;

    // Largest |asin(dot(p_hat, route_normal))| seen: how far the walker ever
    // strayed from the route plane.
    [[nodiscard]] double max_off_route_radians() const;

    // A full lap that touched both poles and crossed at least 4 face seams:
    // travelled >= 2 pi AND both poles AND seam_crossings >= 4.
    [[nodiscard]] bool loop_complete() const;

private:
    Vec3 route_normal_;
    double pole_tolerance_rad_;

    bool has_plane_basis_ = false;
    Vec3 plane_axis_u_{0.0, 0.0, 0.0};
    Vec3 plane_axis_v_{0.0, 0.0, 0.0};
    double previous_angle_ = 0.0;
    double signed_sweep_ = 0.0;

    bool has_previous_face_ = false;
    CubeFace previous_face_ = CubeFace::PositiveZ;
    int seam_crossings_ = 0;
    unsigned faces_visited_mask_ = 0;

    bool visited_north_pole_ = false;
    bool visited_south_pole_ = false;
    double max_off_route_rad_ = 0.0;
};

}  // namespace genesis_sim
