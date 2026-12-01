#include "genesis_sim/great_circle.h"

#include <algorithm>
#include <bit>
#include <cmath>

#include "vec_math.h"

namespace genesis_sim {
namespace {

constexpr double kCirclePi = 3.14159265358979323846;

// Below this length a direction is treated as having no usable component.
constexpr double kCircleDegenerateLength = 1e-12;

double circle_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 circle_cross(Vec3 a, Vec3 b) {
    return Vec3{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Vec3 circle_scaled(Vec3 vector, double factor) {
    return Vec3{vector.x * factor, vector.y * factor, vector.z * factor};
}

Vec3 circle_subtract(Vec3 a, Vec3 b) {
    return Vec3{a.x - b.x, a.y - b.y, a.z - b.z};
}

// `vector` scaled to unit length; the caller guarantees it is not zero.
Vec3 circle_normalized(Vec3 vector) {
    return circle_scaled(vector, 1.0 / detail::safe_length(vector.x, vector.y, vector.z));
}

// Wraps an angle difference into (-pi, pi].
double circle_wrap_angle(double angle) {
    if (angle > kCirclePi) {
        return angle - 2.0 * kCirclePi;
    }
    if (angle <= -kCirclePi) {
        return angle + 2.0 * kCirclePi;
    }
    return angle;
}

}  // namespace

Vec3 great_circle_heading(Vec3 route_normal, Vec3 position, double correction_gain) {
    const double position_length = detail::safe_length(position.x, position.y, position.z);
    if (position_length == 0.0) {
        return Vec3{0.0, 0.0, 0.0};
    }
    const Vec3 position_hat = circle_scaled(position, 1.0 / position_length);

    const Vec3 travel = circle_cross(route_normal, position_hat);
    const double travel_length = detail::safe_length(travel.x, travel.y, travel.z);
    if (travel_length <= kCircleDegenerateLength) {
        return Vec3{0.0, 0.0, 0.0};
    }
    const Vec3 tangent = circle_scaled(travel, 1.0 / travel_length);

    const double off_plane = circle_dot(position_hat, route_normal);
    const Vec3 pulled = circle_subtract(tangent, circle_scaled(route_normal, correction_gain * off_plane));

    // Project onto the tangent plane at `position`. Travelling along the sphere
    // surface cannot move along the radius, so drop that component.
    const Vec3 projected = circle_subtract(pulled, circle_scaled(position_hat, circle_dot(pulled, position_hat)));
    return circle_normalized(projected);
}

LoopTracker::LoopTracker(Vec3 route_normal, double pole_tolerance_rad)
    : route_normal_(route_normal), pole_tolerance_rad_(pole_tolerance_rad) {}

void LoopTracker::observe(Vec3 position) {
    const double position_length = detail::safe_length(position.x, position.y, position.z);
    if (position_length == 0.0) {
        return;
    }
    const Vec3 position_hat = circle_scaled(position, 1.0 / position_length);

    const CubeFace face = direction_to_face_coord(position_hat).face;
    if (has_previous_face_ && face != previous_face_) {
        ++seam_crossings_;
    }
    has_previous_face_ = true;
    previous_face_ = face;
    faces_visited_mask_ |= 1u << static_cast<unsigned>(face);

    const double equatorial_length = detail::safe_length(position_hat.x, position_hat.y, 0.0);
    if (std::atan2(equatorial_length, position_hat.z) <= pole_tolerance_rad_) {
        visited_north_pole_ = true;
    }
    if (std::atan2(equatorial_length, -position_hat.z) <= pole_tolerance_rad_) {
        visited_south_pole_ = true;
    }

    const double off_plane = std::clamp(circle_dot(position_hat, route_normal_), -1.0, 1.0);
    max_off_route_rad_ = std::max(max_off_route_rad_, std::fabs(std::asin(off_plane)));

    // Angle around the route normal, measured in the route plane.
    const Vec3 in_plane = circle_subtract(position_hat, circle_scaled(route_normal_, off_plane));
    const double in_plane_length = detail::safe_length(in_plane.x, in_plane.y, in_plane.z);
    if (in_plane_length <= kCircleDegenerateLength) {
        return;
    }
    if (!has_plane_basis_) {
        // The first usable observation defines angle zero.
        plane_axis_u_ = circle_scaled(in_plane, 1.0 / in_plane_length);
        plane_axis_v_ = circle_cross(route_normal_, plane_axis_u_);
        has_plane_basis_ = true;
        previous_angle_ = 0.0;
        return;
    }
    const double angle = std::atan2(circle_dot(position_hat, plane_axis_v_), circle_dot(position_hat, plane_axis_u_));
    signed_sweep_ += circle_wrap_angle(angle - previous_angle_);
    previous_angle_ = angle;
}

double LoopTracker::travelled_radians() const {
    return std::fabs(signed_sweep_);
}

int LoopTracker::seam_crossings() const {
    return seam_crossings_;
}

int LoopTracker::distinct_faces_visited() const {
    return std::popcount(faces_visited_mask_);
}

bool LoopTracker::visited_north_pole() const {
    return visited_north_pole_;
}

bool LoopTracker::visited_south_pole() const {
    return visited_south_pole_;
}

double LoopTracker::max_off_route_radians() const {
    return max_off_route_rad_;
}

bool LoopTracker::loop_complete() const {
    return travelled_radians() >= 2.0 * kCirclePi && visited_north_pole_ && visited_south_pole_ &&
           seam_crossings_ >= 4;
}

}  // namespace genesis_sim
