#pragma once

#include <cstdint>

#include "genesis_sim/generated/host_types.h"

namespace genesis_sim {

// The six faces of the unit cube, keyed by their outward normal.
enum class CubeFace : std::uint8_t {
    PositiveX,
    NegativeX,
    PositiveY,
    NegativeY,
    PositiveZ,
    NegativeZ,
};

// Maps a point on one cube face to the unit sphere (README section 5: "a round
// planet built like a cube, then inflated").
//
// `u` and `v` are face-plane coordinates in [-1, 1]; `u` runs along the face's
// right axis and `v` along its up axis. The face bases are chosen so shared
// edges agree between neighbouring faces: point(face_a, edge) equals
// point(face_b, matching edge) for every t, which is what lets six face
// quadtrees tile one seamless planet without seams at the joins.
//
// The result is a unit-length direction vector; callers scale by planet radius.
// Deterministic and branch-stable for all finite inputs; NaN/inf inputs are
// rejected by contract (run them through sanitize_vec3 first).
[[nodiscard]] genesis_sim::host::Vec3 cube_sphere_point(CubeFace face, double u, double v);

}  // namespace genesis_sim
