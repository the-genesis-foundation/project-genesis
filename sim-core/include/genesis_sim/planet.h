#pragma once

#include <cstdint>

#include "genesis_sim/cube_sphere.h"
#include "genesis_sim/generated/host_types.h"

namespace genesis_sim {

using Vec3 = host::Vec3;

// A point on one cube face, in the same (face, u, v) convention as
// cube_sphere_point.
struct FaceCoord {
    CubeFace face;
    double u;
    double v;
};

// Inverse of cube_sphere_point: the face whose axis dominates `direction` and
// the (u, v) in [-1, 1] that map back to that direction.
//
// `direction` need not be unit length and may have any finite magnitude. A zero
// vector has no direction and returns {CubeFace::PositiveZ, 0.0, 0.0}.
//
// Ties on a cube edge or corner (two or three axes with equal magnitude) are
// resolved deterministically in favour of the axis tested first: X, then Y,
// then Z. The result is therefore always a face on which the direction lies,
// and the (u, v) of either neighbouring face maps back to the same direction.
[[nodiscard]] FaceCoord direction_to_face_coord(Vec3 direction);

// Procedural terrain: a seeded 3D gradient-noise fBm heightfield over the
// sphere. Everything is hash-based integer arithmetic plus IEEE double math,
// so results are identical across platforms (README section 8).
struct TerrainParams {
    double radius_m;           // mean planet radius, 10000 for Phase 0
    double amplitude_m;        // peak height offset from the mean radius
    double base_wavelength_m;  // wavelength of the largest feature, must be > 0
    int octaves;               // noise layers, each at twice the frequency and half the weight
    std::uint32_t seed;
};

// Height offset in meters from the mean radius at `unit_direction`, sampled
// from the noise field at unit_direction * radius_m / base_wavelength_m.
// The result is always within [-amplitude_m, amplitude_m]; fewer than one
// octave yields 0.0. `unit_direction` must be unit length.
[[nodiscard]] double terrain_height(const TerrainParams& params, Vec3 unit_direction);

// The terrain surface point relative to the planet center:
// unit_direction * (radius_m + terrain_height(params, unit_direction)).
[[nodiscard]] Vec3 surface_point(const TerrainParams& params, Vec3 unit_direction);

// Constant-magnitude radial gravity: a vector of length `surface_gravity`
// pointing from `position` toward `center`. Returns {0, 0, 0} when `position`
// equals `center`, where no direction exists.
[[nodiscard]] Vec3 radial_gravity(Vec3 position, Vec3 center, double surface_gravity);

}  // namespace genesis_sim
