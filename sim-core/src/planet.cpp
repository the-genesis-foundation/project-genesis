#include "genesis_sim/planet.h"

#include <algorithm>
#include <cmath>

#include "vec_math.h"

namespace genesis_sim {
namespace {

// Octaves beyond this would push lattice coordinates toward the int64 range;
// 32 octaves of a 2000 m wavelength is far below one millimetre already.
constexpr int kPlanetMaxOctaves = 32;

// Each octave halves the previous octave's weight.
constexpr double kPlanetOctaveGain = 0.5;

// The 12 edge-midpoint gradients of improved Perlin noise. With these, the
// noise magnitude is bounded by exactly 1: each gradient has two nonzero
// components of magnitude 1, and the weighted sum of |offset| along one axis
// peaks at 0.5 (at the cell middle), so two axes give at most 1.
constexpr int kPlanetGradients[12][3] = {
    {1, 1, 0}, {-1, 1, 0}, {1, -1, 0}, {-1, -1, 0},
    {1, 0, 1}, {-1, 0, 1}, {1, 0, -1}, {-1, 0, -1},
    {0, 1, 1}, {0, -1, 1}, {0, 1, -1}, {0, -1, -1},
};

// splitmix64: a fixed integer permutation, identical on every platform.
std::uint64_t planet_splitmix64(std::uint64_t value) {
    value += 0x9E3779B97F4A7C15ULL;
    value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;
    value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;
    return value ^ (value >> 31);
}

std::uint64_t planet_lattice_hash(std::uint64_t stream, std::int64_t lattice_x,
                                  std::int64_t lattice_y, std::int64_t lattice_z) {
    std::uint64_t hash = planet_splitmix64(stream ^ static_cast<std::uint64_t>(lattice_x));
    hash = planet_splitmix64(hash ^ static_cast<std::uint64_t>(lattice_y));
    return planet_splitmix64(hash ^ static_cast<std::uint64_t>(lattice_z));
}

double planet_fade(double t) {
    return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}

double planet_lerp(double from, double to, double t) {
    return from + t * (to - from);
}

double planet_corner_contribution(std::uint64_t stream, std::int64_t lattice_x,
                                  std::int64_t lattice_y, std::int64_t lattice_z, double offset_x,
                                  double offset_y, double offset_z) {
    const int* gradient = kPlanetGradients[(planet_lattice_hash(stream, lattice_x, lattice_y, lattice_z) >> 32) % 12];
    return gradient[0] * offset_x + gradient[1] * offset_y + gradient[2] * offset_z;
}

// Improved-Perlin gradient noise in [-1, 1], zero at lattice points.
double planet_gradient_noise(std::uint64_t stream, double x, double y, double z) {
    const double floor_x = std::floor(x);
    const double floor_y = std::floor(y);
    const double floor_z = std::floor(z);
    const auto lattice_x = static_cast<std::int64_t>(floor_x);
    const auto lattice_y = static_cast<std::int64_t>(floor_y);
    const auto lattice_z = static_cast<std::int64_t>(floor_z);
    const double fraction_x = x - floor_x;
    const double fraction_y = y - floor_y;
    const double fraction_z = z - floor_z;

    const double fade_x = planet_fade(fraction_x);
    const double fade_y = planet_fade(fraction_y);
    const double fade_z = planet_fade(fraction_z);

    const auto corner = [&](std::int64_t step_x, std::int64_t step_y, std::int64_t step_z) {
        return planet_corner_contribution(stream, lattice_x + step_x, lattice_y + step_y,
                                          lattice_z + step_z, fraction_x - static_cast<double>(step_x),
                                          fraction_y - static_cast<double>(step_y),
                                          fraction_z - static_cast<double>(step_z));
    };

    const double along_x_00 = planet_lerp(corner(0, 0, 0), corner(1, 0, 0), fade_x);
    const double along_x_10 = planet_lerp(corner(0, 1, 0), corner(1, 1, 0), fade_x);
    const double along_x_01 = planet_lerp(corner(0, 0, 1), corner(1, 0, 1), fade_x);
    const double along_x_11 = planet_lerp(corner(0, 1, 1), corner(1, 1, 1), fade_x);
    const double along_y_0 = planet_lerp(along_x_00, along_x_10, fade_y);
    const double along_y_1 = planet_lerp(along_x_01, along_x_11, fade_y);
    return planet_lerp(along_y_0, along_y_1, fade_z);
}

}  // namespace

FaceCoord direction_to_face_coord(Vec3 direction) {
    const double magnitude_x = std::fabs(direction.x);
    const double magnitude_y = std::fabs(direction.y);
    const double magnitude_z = std::fabs(direction.z);
    if (magnitude_x == 0.0 && magnitude_y == 0.0 && magnitude_z == 0.0) {
        return FaceCoord{CubeFace::PositiveZ, 0.0, 0.0};
    }

    // An exact tie keeps the earlier axis (X, then Y, then Z).
    if (magnitude_x >= magnitude_y && magnitude_x >= magnitude_z) {
        if (direction.x > 0.0) {
            return FaceCoord{CubeFace::PositiveX, -direction.z / magnitude_x, direction.y / magnitude_x};
        }
        return FaceCoord{CubeFace::NegativeX, direction.z / magnitude_x, direction.y / magnitude_x};
    }
    if (magnitude_y >= magnitude_z) {
        if (direction.y > 0.0) {
            return FaceCoord{CubeFace::PositiveY, direction.x / magnitude_y, -direction.z / magnitude_y};
        }
        return FaceCoord{CubeFace::NegativeY, direction.x / magnitude_y, direction.z / magnitude_y};
    }
    if (direction.z > 0.0) {
        return FaceCoord{CubeFace::PositiveZ, direction.x / magnitude_z, direction.y / magnitude_z};
    }
    return FaceCoord{CubeFace::NegativeZ, -direction.x / magnitude_z, direction.y / magnitude_z};
}

double terrain_height(const TerrainParams& params, Vec3 unit_direction) {
    const int octaves = std::min(params.octaves, kPlanetMaxOctaves);
    const double scale = params.radius_m / params.base_wavelength_m;
    const double base_x = unit_direction.x * scale;
    const double base_y = unit_direction.y * scale;
    const double base_z = unit_direction.z * scale;
    const std::uint64_t seed_stream = planet_splitmix64(params.seed);

    double weighted_sum = 0.0;
    double weight_total = 0.0;
    double weight = 1.0;
    double frequency = 1.0;
    for (int octave = 0; octave < octaves; ++octave) {
        // Fixed fractional offsets keep the octaves' zero-valued lattice points
        // from coinciding, which would pin the terrain flat at shared points.
        const double shift = static_cast<double>(octave);
        const double noise = planet_gradient_noise(
            seed_stream + static_cast<std::uint64_t>(octave), base_x * frequency + shift * 31.41,
            base_y * frequency + shift * 27.18, base_z * frequency + shift * 17.32);
        weighted_sum += weight * noise;
        weight_total += weight;
        weight *= kPlanetOctaveGain;
        frequency *= 2.0;
    }
    if (weight_total == 0.0) {
        return 0.0;
    }
    // |noise| <= 1 makes |weighted_sum / weight_total| <= 1 mathematically; the
    // clamp only absorbs final-ulp rounding.
    const double normalized = std::clamp(weighted_sum / weight_total, -1.0, 1.0);
    return normalized * params.amplitude_m;
}

Vec3 surface_point(const TerrainParams& params, Vec3 unit_direction) {
    const double radius = params.radius_m + terrain_height(params, unit_direction);
    return Vec3{unit_direction.x * radius, unit_direction.y * radius, unit_direction.z * radius};
}

Vec3 radial_gravity(Vec3 position, Vec3 center, double surface_gravity) {
    const double offset_x = center.x - position.x;
    const double offset_y = center.y - position.y;
    const double offset_z = center.z - position.z;
    const double distance = detail::safe_length(offset_x, offset_y, offset_z);
    if (distance == 0.0) {
        return Vec3{0.0, 0.0, 0.0};
    }
    const double scale = surface_gravity / distance;
    return Vec3{offset_x * scale, offset_y * scale, offset_z * scale};
}

}  // namespace genesis_sim
