#include "genesis_sim/terrain_chunks.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "check.h"

using genesis_sim::ChunkGrid;
using genesis_sim::ChunkKey;
using genesis_sim::ChunkMesh;
using genesis_sim::CubeFace;
using genesis_sim::FaceCoord;
using genesis_sim::TerrainParams;
using genesis_sim::Vec3;
using genesis_sim::build_chunk_mesh;
using genesis_sim::chunk_key_id;
using genesis_sim::cube_sphere_point;
using genesis_sim::direction_to_face_coord;

namespace {

constexpr double kPi = 3.14159265358979323846;

constexpr TerrainParams kPhase0Terrain{10000.0, 40.0, 2000.0, 5, 0x5EEDu};

constexpr CubeFace kAllFaces[] = {CubeFace::PositiveX, CubeFace::NegativeX, CubeFace::PositiveY,
                                  CubeFace::NegativeY, CubeFace::PositiveZ, CubeFace::NegativeZ};

double length(const Vec3& v) {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

double distance_between(const Vec3& a, const Vec3& b) {
    return length(Vec3{a.x - b.x, a.y - b.y, a.z - b.z});
}

bool bits_equal(const Vec3& a, const Vec3& b) {
    return std::memcmp(&a, &b, sizeof(Vec3)) == 0;
}

Vec3 normalized(const Vec3& v) {
    const double inverse_length = 1.0 / length(v);
    return Vec3{v.x * inverse_length, v.y * inverse_length, v.z * inverse_length};
}

Vec3 vertex_at(const ChunkMesh& mesh, int quads_per_chunk, int i, int j) {
    return mesh.positions[static_cast<std::size_t>(j * (quads_per_chunk + 1) + i)];
}

bool is_finite(const Vec3& v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// True when every triangle's geometric normal points away from the center.
bool all_triangles_face_outward(const ChunkMesh& mesh) {
    for (std::size_t index = 0; index + 2 < mesh.triangles.size(); index += 3) {
        const Vec3 a = mesh.positions[mesh.triangles[index]];
        const Vec3 b = mesh.positions[mesh.triangles[index + 1]];
        const Vec3 c = mesh.positions[mesh.triangles[index + 2]];
        const Vec3 ab{b.x - a.x, b.y - a.y, b.z - a.z};
        const Vec3 ac{c.x - a.x, c.y - a.y, c.z - a.z};
        const Vec3 normal{ab.y * ac.z - ab.z * ac.y, ab.z * ac.x - ab.x * ac.z,
                          ab.x * ac.y - ab.y * ac.x};
        if (!(normal.x * a.x + normal.y * a.y + normal.z * a.z > 0.0)) {
            return false;
        }
    }
    return true;
}

void test_build_chunk_mesh_has_the_documented_vertex_and_triangle_counts() {
    const int quads = 8;
    const ChunkMesh mesh = build_chunk_mesh(kPhase0Terrain, ChunkKey{CubeFace::PositiveZ, 1, 2}, 4, quads);
    CHECK(mesh.positions.size() == static_cast<std::size_t>((quads + 1) * (quads + 1)));
    CHECK(mesh.triangles.size() == static_cast<std::size_t>(2 * quads * quads * 3));
    for (const std::uint32_t index : mesh.triangles) {
        CHECK(index < mesh.positions.size());
    }
}

void test_build_chunk_mesh_vertices_sit_on_the_terrain_surface() {
    const int chunks = 4;
    const int quads = 8;
    const ChunkKey key{CubeFace::NegativeY, 3, 1};
    const ChunkMesh mesh = build_chunk_mesh(kPhase0Terrain, key, chunks, quads);
    for (int j = 0; j <= quads; ++j) {
        for (int i = 0; i <= quads; ++i) {
            const double u = -1.0 + 2.0 * (key.x * quads + i) / (chunks * quads);
            const double v = -1.0 + 2.0 * (key.y * quads + j) / (chunks * quads);
            const Vec3 expected =
                genesis_sim::surface_point(kPhase0Terrain, cube_sphere_point(key.face, u, v));
            CHECK(bits_equal(vertex_at(mesh, quads, i, j), expected));
        }
    }
}

void test_build_chunk_mesh_is_finite_and_outward_on_every_chunk() {
    const int chunks = 4;
    const int quads = 8;
    for (const CubeFace face : kAllFaces) {
        for (int y = 0; y < chunks; ++y) {
            for (int x = 0; x < chunks; ++x) {
                const ChunkMesh mesh = build_chunk_mesh(kPhase0Terrain, ChunkKey{face, x, y}, chunks, quads);
                for (const Vec3& position : mesh.positions) {
                    CHECK(is_finite(position));
                }
                CHECK(all_triangles_face_outward(mesh));
            }
        }
    }
}

void test_build_chunk_mesh_triangles_face_outward_in_corner_chunks() {
    // Fine chunks (about 15 m quads) in the three chunks meeting at every cube
    // corner, where the cube-to-sphere mapping is most distorted.
    const int chunks = 16;
    const int quads = 16;
    const int last = chunks - 1;
    for (const CubeFace face : kAllFaces) {
        const int corner_indices[] = {0, last};
        for (const int x : corner_indices) {
            for (const int y : corner_indices) {
                const ChunkMesh mesh = build_chunk_mesh(kPhase0Terrain, ChunkKey{face, x, y}, chunks, quads);
                CHECK(all_triangles_face_outward(mesh));
            }
        }
    }
}

void test_build_chunk_mesh_shares_bit_identical_edges_within_a_face() {
    const int chunks = 4;
    const int quads = 8;
    for (const CubeFace face : kAllFaces) {
        for (int y = 0; y < chunks; ++y) {
            for (int x = 0; x + 1 < chunks; ++x) {
                const ChunkMesh left = build_chunk_mesh(kPhase0Terrain, ChunkKey{face, x, y}, chunks, quads);
                const ChunkMesh right = build_chunk_mesh(kPhase0Terrain, ChunkKey{face, x + 1, y}, chunks, quads);
                for (int j = 0; j <= quads; ++j) {
                    CHECK(bits_equal(vertex_at(left, quads, quads, j), vertex_at(right, quads, 0, j)));
                }
            }
        }
        for (int x = 0; x < chunks; ++x) {
            for (int y = 0; y + 1 < chunks; ++y) {
                const ChunkMesh lower = build_chunk_mesh(kPhase0Terrain, ChunkKey{face, x, y}, chunks, quads);
                const ChunkMesh upper = build_chunk_mesh(kPhase0Terrain, ChunkKey{face, x, y + 1}, chunks, quads);
                for (int i = 0; i <= quads; ++i) {
                    CHECK(bits_equal(vertex_at(lower, quads, i, quads), vertex_at(upper, quads, i, 0)));
                }
            }
        }
    }
}

void test_build_chunk_mesh_edges_agree_across_cube_edges() {
    const int chunks = 4;
    const int quads = 8;
    const int last = chunks - 1;
    const double tolerance_m = 1e-9;
    for (int along = 0; along < chunks; ++along) {
        // +Z u=+1 edge == +X u=-1 edge.
        const ChunkMesh z_face = build_chunk_mesh(kPhase0Terrain, ChunkKey{CubeFace::PositiveZ, last, along}, chunks, quads);
        const ChunkMesh x_face = build_chunk_mesh(kPhase0Terrain, ChunkKey{CubeFace::PositiveX, 0, along}, chunks, quads);
        for (int j = 0; j <= quads; ++j) {
            CHECK(distance_between(vertex_at(z_face, quads, quads, j), vertex_at(x_face, quads, 0, j)) < tolerance_m);
        }

        // +Z v=+1 edge == +Y v=-1 edge.
        const ChunkMesh z_top = build_chunk_mesh(kPhase0Terrain, ChunkKey{CubeFace::PositiveZ, along, last}, chunks, quads);
        const ChunkMesh y_bottom = build_chunk_mesh(kPhase0Terrain, ChunkKey{CubeFace::PositiveY, along, 0}, chunks, quads);
        for (int i = 0; i <= quads; ++i) {
            CHECK(distance_between(vertex_at(z_top, quads, i, quads), vertex_at(y_bottom, quads, i, 0)) < tolerance_m);
        }

        // -Z v=+1 edge == +Y v=+1 edge, with the parameter flipped: the two
        // faces walk that shared edge in opposite directions.
        const ChunkMesh back_top = build_chunk_mesh(kPhase0Terrain, ChunkKey{CubeFace::NegativeZ, along, last}, chunks, quads);
        const ChunkMesh y_top = build_chunk_mesh(kPhase0Terrain, ChunkKey{CubeFace::PositiveY, last - along, last}, chunks, quads);
        for (int i = 0; i <= quads; ++i) {
            CHECK(distance_between(vertex_at(back_top, quads, i, quads),
                                   vertex_at(y_top, quads, quads - i, quads)) < tolerance_m);
        }
    }
}

void test_build_chunk_mesh_corner_vertex_agrees_on_all_three_faces() {
    const int chunks = 4;
    const int quads = 8;
    const int last = chunks - 1;
    // The (1, 1, 1) cube corner: +Z (u=1, v=1), +X (u=-1, v=1), +Y (u=1, v=-1).
    const ChunkMesh z_face = build_chunk_mesh(kPhase0Terrain, ChunkKey{CubeFace::PositiveZ, last, last}, chunks, quads);
    const ChunkMesh x_face = build_chunk_mesh(kPhase0Terrain, ChunkKey{CubeFace::PositiveX, 0, last}, chunks, quads);
    const ChunkMesh y_face = build_chunk_mesh(kPhase0Terrain, ChunkKey{CubeFace::PositiveY, last, 0}, chunks, quads);
    const Vec3 from_z = vertex_at(z_face, quads, quads, quads);
    CHECK(distance_between(from_z, vertex_at(x_face, quads, 0, quads)) < 1e-9);
    CHECK(distance_between(from_z, vertex_at(y_face, quads, quads, 0)) < 1e-9);
}

void test_chunk_key_id_is_dense_unique_and_equality_matches() {
    const int chunks = 5;
    std::vector<int> seen(static_cast<std::size_t>(6 * chunks * chunks), 0);
    for (const CubeFace face : kAllFaces) {
        for (int y = 0; y < chunks; ++y) {
            for (int x = 0; x < chunks; ++x) {
                const ChunkKey key{face, x, y};
                const std::uint32_t id = chunk_key_id(key, chunks);
                CHECK(id < seen.size());
                ++seen[id];
                const ChunkKey same{face, x, y};
                const ChunkKey shifted_x{face, x + 1, y};
                const ChunkKey shifted_y{face, x, y + 1};
                CHECK(key == same);
                CHECK(!(key == shifted_x));
                CHECK(!(key == shifted_y));
            }
        }
    }
    for (const int count : seen) {
        CHECK(count == 1);
    }
    const ChunkKey positive{CubeFace::PositiveX, 0, 0};
    const ChunkKey negative{CubeFace::NegativeX, 0, 0};
    CHECK(!(positive == negative));
}

// Center direction of a chunk, computed independently of ChunkGrid.
Vec3 reference_center(ChunkKey key, int chunks) {
    const double u = -1.0 + 2.0 * (key.x + 0.5) / chunks;
    const double v = -1.0 + 2.0 * (key.y + 0.5) / chunks;
    return cube_sphere_point(key.face, u, v);
}

double angle_between(const Vec3& a, const Vec3& b) {
    const Vec3 cross{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    return std::atan2(length(cross), a.x * b.x + a.y * b.y + a.z * b.z);
}

std::vector<ChunkKey> brute_force_chunks_within(int chunks, const Vec3& direction, double max_angle) {
    std::vector<ChunkKey> result;
    for (const CubeFace face : kAllFaces) {
        for (int y = 0; y < chunks; ++y) {
            for (int x = 0; x < chunks; ++x) {
                const ChunkKey key{face, x, y};
                if (angle_between(reference_center(key, chunks), direction) <= max_angle) {
                    result.push_back(key);
                }
            }
        }
    }
    return result;
}

bool contains_key(const std::vector<ChunkKey>& keys, ChunkKey wanted) {
    return std::any_of(keys.begin(), keys.end(), [&](ChunkKey key) { return key == wanted; });
}

int distinct_face_count(const std::vector<ChunkKey>& keys) {
    bool seen[6] = {};
    for (const ChunkKey key : keys) {
        seen[static_cast<int>(key.face)] = true;
    }
    return static_cast<int>(std::count(seen, seen + 6, true));
}

void test_chunk_grid_returns_the_chunk_containing_the_query_direction() {
    const int chunks = 8;
    const ChunkGrid grid(chunks);
    CHECK(grid.chunks_per_face() == chunks);
    const double half_diagonal_bound = 0.3;
    for (int index = 0; index < 500; ++index) {
        const double z = 1.0 - 2.0 * (index + 0.5) / 500;
        const double ring = std::sqrt(1.0 - z * z);
        const double angle = kPi * (3.0 - std::sqrt(5.0)) * index;
        const Vec3 direction{ring * std::cos(angle), ring * std::sin(angle), z};
        const FaceCoord coord = direction_to_face_coord(direction);
        const int x = std::min(static_cast<int>(std::floor((coord.u + 1.0) * 0.5 * chunks)), chunks - 1);
        const int y = std::min(static_cast<int>(std::floor((coord.v + 1.0) * 0.5 * chunks)), chunks - 1);
        CHECK(contains_key(grid.chunks_within(direction, half_diagonal_bound), ChunkKey{coord.face, x, y}));
    }
}

void test_chunk_grid_spans_two_or_three_faces_near_edges_and_corners() {
    const ChunkGrid grid(8);
    const double angle = 0.25;
    const std::vector<ChunkKey> near_edge = grid.chunks_within(normalized(Vec3{1.0, 0.0, 1.0}), angle);
    CHECK(distinct_face_count(near_edge) == 2);
    const std::vector<ChunkKey> near_corner = grid.chunks_within(normalized(Vec3{1.0, 1.0, 1.0}), angle);
    CHECK(distinct_face_count(near_corner) == 3);
    const std::vector<ChunkKey> mid_face = grid.chunks_within(Vec3{0.0, 0.0, 1.0}, 0.3);
    CHECK(distinct_face_count(mid_face) == 1);
}

void test_chunk_grid_matches_a_brute_force_search_and_is_deterministic() {
    const int chunks = 6;
    const ChunkGrid grid(chunks);
    const Vec3 directions[] = {
        normalized(Vec3{1.0, 1.0, 1.0}), normalized(Vec3{1.0, 0.0, 1.0}), Vec3{0.0, 0.0, -1.0},
        normalized(Vec3{0.3, -0.8, 0.5}), normalized(Vec3{-1.0, -1.0, 0.0}),
    };
    const double angles[] = {0.123, 0.4, 0.9, 1.7};
    for (const Vec3& direction : directions) {
        for (const double angle : angles) {
            const std::vector<ChunkKey> found = grid.chunks_within(direction, angle);
            const std::vector<ChunkKey> expected = brute_force_chunks_within(chunks, direction, angle);
            CHECK(found.size() == expected.size());
            for (std::size_t index = 0; index < found.size(); ++index) {
                CHECK(found[index] == expected[index]);
            }
            const std::vector<ChunkKey> again = grid.chunks_within(direction, angle);
            CHECK(again.size() == found.size());
            for (std::size_t index = 0; index < found.size(); ++index) {
                CHECK(again[index] == found[index]);
            }
        }
    }
}

void test_chunk_grid_handles_degenerate_angles_and_directions() {
    const int chunks = 3;
    const ChunkGrid grid(chunks);
    const Vec3 direction{0.0, 0.0, 1.0};
    CHECK(grid.chunks_within(direction, -0.1).empty());
    CHECK(grid.chunks_within(Vec3{0.0, 0.0, 0.0}, 1.0).empty());
    CHECK(grid.chunks_within(direction, kPi).size() == static_cast<std::size_t>(6 * chunks * chunks));
    CHECK(grid.chunks_within(direction, 10.0).size() == static_cast<std::size_t>(6 * chunks * chunks));
}

}  // namespace

int main() {
    test_build_chunk_mesh_has_the_documented_vertex_and_triangle_counts();
    test_build_chunk_mesh_vertices_sit_on_the_terrain_surface();
    test_build_chunk_mesh_is_finite_and_outward_on_every_chunk();
    test_build_chunk_mesh_triangles_face_outward_in_corner_chunks();
    test_build_chunk_mesh_shares_bit_identical_edges_within_a_face();
    test_build_chunk_mesh_edges_agree_across_cube_edges();
    test_build_chunk_mesh_corner_vertex_agrees_on_all_three_faces();
    test_chunk_key_id_is_dense_unique_and_equality_matches();
    test_chunk_grid_returns_the_chunk_containing_the_query_direction();
    test_chunk_grid_spans_two_or_three_faces_near_edges_and_corners();
    test_chunk_grid_matches_a_brute_force_search_and_is_deterministic();
    test_chunk_grid_handles_degenerate_angles_and_directions();
    std::printf("test_terrain_chunks: all checks passed\n");
    return 0;
}
