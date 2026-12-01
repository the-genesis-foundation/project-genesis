#pragma once

#include "genesis_sim/generated/host_types.h"

namespace genesis_sim {

// Composable signed distance field primitives, the mathematical floor of the
// Matter & Geometry and Planet & Spatial domains (docs/ARCHITECTURE_AND_PLAN.md,
// section 1.3). Each function returns the signed distance to the closest
// surface: negative inside, zero on the surface, positive outside. CSG
// combinators take two already-computed distances, so any expression tree
// composes the same way.
//
// Determinism contract (README section 8): every function is branch-stable for
// finite inputs and free of floating-point contraction; callers sanitize
// hostile inputs with sanitize_vec3 first. For finite inputs every result is
// finite: a distance beyond the double range saturates at +/-DBL_MAX, so any
// composition of these functions stays finite too.

// Distance to the surface of a sphere at `center` with the given radius.
[[nodiscard]] double sdf_sphere(host::Vec3 point, host::Vec3 center, double radius);

// Distance to the surface of an axis-aligned box given by half extents.
[[nodiscard]] double sdf_box(host::Vec3 point, host::Vec3 half_extents);

// Distance to a plane. `unit_normal` must already be unit length (the caller
// owns normalization; this function stays branch-free); `offset` shifts the
// plane along the normal.
[[nodiscard]] double sdf_plane(host::Vec3 point, host::Vec3 unit_normal, double offset);

// Union: inside either shape. The closer surface wins (plain minimum).
[[nodiscard]] double sdf_union(double a, double b);

// Intersection: inside both shapes. The farther surface wins.
[[nodiscard]] double sdf_intersect(double a, double b);

// Subtraction: shape a minus shape b.
[[nodiscard]] double sdf_subtract(double a, double b);

// Smooth blend (smooth minimum) of two distances. A `blend_width` of zero
// degrades exactly to sdf_union; positive widths round the interior corners
// over roughly that distance.
[[nodiscard]] double sdf_smooth_blend(double a, double b, double blend_width);

}  // namespace genesis_sim
