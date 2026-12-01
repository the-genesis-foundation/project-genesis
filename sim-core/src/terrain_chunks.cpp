#include "genesis_sim/terrain_chunks.h"

#include <cmath>

#include "vec_math.h"

namespace genesis_sim {
namespace {

constexpr double kChunksPi = 3.14159265358979323846;

// Face coordinate along one axis for grid line `grid_index` of `grid_size`.
// Both chunks sharing a grid line compute it from the same integers, which is
// what makes shared edges bit-identical.
double chunks_face_coordinate(int grid_index, int grid_size) {
    return -1.0 + 2.0 * static_cast<double>(grid_index) / static_cast<double>(grid_size);
}

}  // namespace

ChunkMesh build_chunk_mesh(const TerrainParams& params, ChunkKey key, int chunks_per_face,
                           int quads_per_chunk) {
    const int grid_size = chunks_per_face * quads_per_chunk;
    const int row_vertices = quads_per_chunk + 1;

    ChunkMesh mesh;
    mesh.positions.reserve(static_cast<std::size_t>(row_vertices) * static_cast<std::size_t>(row_vertices));
    for (int j = 0; j < row_vertices; ++j) {
        const double v = chunks_face_coordinate(key.y * quads_per_chunk + j, grid_size);
        for (int i = 0; i < row_vertices; ++i) {
            const double u = chunks_face_coordinate(key.x * quads_per_chunk + i, grid_size);
            mesh.positions.push_back(surface_point(params, cube_sphere_point(key.face, u, v)));
        }
    }

    mesh.triangles.reserve(static_cast<std::size_t>(quads_per_chunk) *
                           static_cast<std::size_t>(quads_per_chunk) * 6);
    for (int j = 0; j < quads_per_chunk; ++j) {
        for (int i = 0; i < quads_per_chunk; ++i) {
            // Quad corners: a = (i, j), b = (i + 1, j), c = (i, j + 1), d = (i + 1, j + 1).
            // u grows toward b and v toward c, and every face basis is
            // right-handed with u x v along the outward normal, so (a, b, c)
            // and (b, d, c) both wind outward.
            const auto a = static_cast<std::uint32_t>(j * row_vertices + i);
            const std::uint32_t b = a + 1;
            const std::uint32_t c = a + static_cast<std::uint32_t>(row_vertices);
            const std::uint32_t d = c + 1;
            mesh.triangles.insert(mesh.triangles.end(), {a, b, c, b, d, c});
        }
    }
    return mesh;
}

ChunkGrid::ChunkGrid(int chunks_per_face) : chunks_per_face_(chunks_per_face) {
    const auto per_face = static_cast<std::size_t>(chunks_per_face);
    center_directions_.resize(6 * per_face * per_face);
    for (std::uint8_t face_index = 0; face_index < 6; ++face_index) {
        const auto face = static_cast<CubeFace>(face_index);
        for (int y = 0; y < chunks_per_face; ++y) {
            for (int x = 0; x < chunks_per_face; ++x) {
                const double u = -1.0 + 2.0 * (x + 0.5) / chunks_per_face;
                const double v = -1.0 + 2.0 * (y + 0.5) / chunks_per_face;
                center_directions_[chunk_key_id(ChunkKey{face, x, y}, chunks_per_face)] =
                    cube_sphere_point(face, u, v);
            }
        }
    }
}

int ChunkGrid::chunks_per_face() const {
    return chunks_per_face_;
}

std::vector<ChunkKey> ChunkGrid::chunks_within(Vec3 unit_direction, double max_angle_rad) const {
    std::vector<ChunkKey> result;
    const double direction_length =
        detail::safe_length(unit_direction.x, unit_direction.y, unit_direction.z);
    if (direction_length == 0.0 || max_angle_rad < 0.0) {
        return result;
    }

    const bool is_everything = max_angle_rad >= kChunksPi;
    const double minimum_cosine = std::cos(max_angle_rad);
    const auto per_face = static_cast<std::uint32_t>(chunks_per_face_);
    for (std::uint32_t id = 0; id < center_directions_.size(); ++id) {
        const Vec3& center = center_directions_[id];
        const double cosine =
            (center.x * unit_direction.x + center.y * unit_direction.y + center.z * unit_direction.z) /
            direction_length;
        if (is_everything || cosine >= minimum_cosine) {
            const std::uint32_t face_row = id / per_face;
            result.push_back(ChunkKey{static_cast<CubeFace>(face_row / per_face),
                                      static_cast<int>(id % per_face),
                                      static_cast<int>(face_row % per_face)});
        }
    }
    return result;
}

}  // namespace genesis_sim
