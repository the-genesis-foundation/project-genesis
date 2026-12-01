#pragma once

#include <cstdint>
#include <vector>

#include "genesis_sim/cube_sphere.h"
#include "genesis_sim/generated/host_types.h"
#include "genesis_sim/planet.h"

namespace genesis_sim {

// One square patch of one cube face. Each face is split into
// chunks_per_face x chunks_per_face chunks; `x` runs along the face's u axis
// and `y` along its v axis, both in [0, chunks_per_face).
struct ChunkKey {
    CubeFace face;
    int x;
    int y;
};

[[nodiscard]] inline bool operator==(ChunkKey a, ChunkKey b) {
    return a.face == b.face && a.x == b.x && a.y == b.y;
}

// Dense, stable id in [0, 6 * chunks_per_face^2): face-major, then y, then x.
// Usable as a map key and as the canonical chunk ordering.
[[nodiscard]] inline std::uint32_t chunk_key_id(ChunkKey key, int chunks_per_face) {
    const auto per_face = static_cast<std::uint32_t>(chunks_per_face);
    return (static_cast<std::uint32_t>(key.face) * per_face + static_cast<std::uint32_t>(key.y)) *
               per_face +
           static_cast<std::uint32_t>(key.x);
}

// Triangle mesh for one chunk, positions in meters relative to the planet
// center.
struct ChunkMesh {
    // (quads_per_chunk + 1)^2 vertices, row-major: vertex (i, j), with i along
    // u and j along v, is positions[j * (quads_per_chunk + 1) + i].
    std::vector<Vec3> positions;
    // 2 * quads_per_chunk^2 triangles, 3 indices into `positions` each.
    std::vector<std::uint32_t> triangles;
};

// Builds the mesh of chunk `key`. Vertex (i, j) of chunk (x, y) sits at face
// coordinate
//   u = -1 + 2 * (x * quads_per_chunk + i) / (chunks_per_face * quads_per_chunk)
// and the same for v with y and j, computed from the integer grid index so
// that every shared edge is built from bit-identical inputs: neighbouring
// chunks on one face share bit-identical edge vertices, and chunks on two faces
// meeting at a cube edge agree to within floating-point rounding of
// cube_sphere_point. Each vertex is cube_sphere_point mapped through
// surface_point, so the planet's terrain is baked into the mesh.
//
// Winding: for every triangle (a, b, c), (b - a) x (c - a) points outward, that
// is, has a positive dot product with the vertex position, in this
// right-handed math space. Adapters that render in a left-handed engine space
// must flip the winding there. `chunks_per_face` and `quads_per_chunk` must be
// at least 1 and `key` must be inside the grid.
[[nodiscard]] ChunkMesh build_chunk_mesh(const TerrainParams& params, ChunkKey key,
                                         int chunks_per_face, int quads_per_chunk);

// Chunk center directions cached once, queried by angle.
class ChunkGrid {
public:
    explicit ChunkGrid(int chunks_per_face);

    [[nodiscard]] int chunks_per_face() const;

    // Every chunk whose center direction lies within `max_angle_rad` of
    // `unit_direction`, in ascending chunk_key_id order (so deterministic).
    // The test is on chunk centers only: a chunk that contains the direction
    // but whose center is farther than the angle is not returned, so callers
    // should pass at least the angular half-diagonal of a chunk to be sure of
    // getting the containing chunk. A zero `unit_direction` or a negative angle
    // returns nothing; an angle of pi or more returns every chunk.
    [[nodiscard]] std::vector<ChunkKey> chunks_within(Vec3 unit_direction,
                                                      double max_angle_rad) const;

private:
    int chunks_per_face_;
    std::vector<Vec3> center_directions_;  // indexed by chunk_key_id
};

}  // namespace genesis_sim
