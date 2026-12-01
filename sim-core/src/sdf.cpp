#include "genesis_sim/sdf.h"

#include <algorithm>
#include <cmath>

#include "vec_math.h"

namespace genesis_sim {

double sdf_sphere(host::Vec3 point, host::Vec3 center, double radius) {
    return detail::saturate(
        detail::safe_length(point.x - center.x, point.y - center.y, point.z - center.z) - radius);
}

double sdf_box(host::Vec3 point, host::Vec3 half_extents) {
    const double qx = std::fabs(point.x) - half_extents.x;
    const double qy = std::fabs(point.y) - half_extents.y;
    const double qz = std::fabs(point.z) - half_extents.z;
    const double outside = detail::safe_length(std::max(qx, 0.0), std::max(qy, 0.0), std::max(qz, 0.0));
    const double inside = std::min(std::max(std::max(qx, qy), qz), 0.0);
    return outside + inside;
}

double sdf_plane(host::Vec3 point, host::Vec3 unit_normal, double offset) {
    return detail::saturate(
        point.x * unit_normal.x + point.y * unit_normal.y + point.z * unit_normal.z - offset);
}

double sdf_union(double a, double b) {
    return std::min(a, b);
}

double sdf_intersect(double a, double b) {
    return std::max(a, b);
}

double sdf_subtract(double a, double b) {
    return std::max(a, -b);
}

double sdf_smooth_blend(double a, double b, double blend_width) {
    if (blend_width == 0.0) {
        return sdf_union(a, b);
    }
    const double h = std::clamp(0.5 + 0.5 * (b - a) / blend_width, 0.0, 1.0);
    // b*(1-h) + a*h is algebraically identical to b + h*(a-b) but never
    // computes the difference, so clamped-h times an extreme (a-b) cannot
    // produce 0 * inf = NaN.
    const double blended = b * (1.0 - h) + a * h;
    // Subtracting the bump pulls the surface outward along the seam (a
    // fillet); adding it would carve a groove instead.
    return detail::saturate(blended - blend_width * h * (1.0 - h));
}

}  // namespace genesis_sim
