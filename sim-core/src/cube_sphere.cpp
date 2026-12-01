#include "genesis_sim/cube_sphere.h"

#include <algorithm>
#include <cmath>

namespace genesis_sim {
namespace {

struct FaceBasis {
    double normal[3];
    double right[3];
    double up[3];
};

// Right-handed bases with outward normals. Each face's `right`/`up` axes are
// rotated so that shared edges line up between adjacent faces (see the header):
// the +Z face's u=+1 edge equals the +X face's u=-1 edge point for point, and
// the +Z face's v=+1 edge equals the +Y face's v=-1 edge, and so on around.
constexpr FaceBasis kFaceBases[] = {
    /* PositiveX */ {{1, 0, 0}, {0, 0, -1}, {0, 1, 0}},
    /* NegativeX */ {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}},
    /* PositiveY */ {{0, 1, 0}, {1, 0, 0}, {0, 0, -1}},
    /* NegativeY */ {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}},
    /* PositiveZ */ {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}},
    /* NegativeZ */ {{0, 0, -1}, {-1, 0, 0}, {0, 1, 0}},
};

}  // namespace

genesis_sim::host::Vec3 cube_sphere_point(CubeFace face, double u, double v) {
    const FaceBasis& basis = kFaceBases[static_cast<std::uint8_t>(face)];
    const double x = basis.normal[0] + basis.right[0] * u + basis.up[0] * v;
    const double y = basis.normal[1] + basis.right[1] * u + basis.up[1] * v;
    const double z = basis.normal[2] + basis.right[2] * u + basis.up[2] * v;

    // Scale-safe normalization. Every face point keeps a normal-axis component
    // of exactly +/-1 (right and up are orthogonal to the normal), so the
    // largest component magnitude is at least 1 and dividing by it first can
    // never overflow, even for face coordinates near the f64 range. A naive
    // sqrt(x*x + y*y + z*z) overflows there and would silently emit (0,0,0).
    const double magnitude =
        std::max(std::max(std::fabs(x), std::fabs(y)), std::fabs(z));
    const double scaled_x = x / magnitude;
    const double scaled_y = y / magnitude;
    const double scaled_z = z / magnitude;
    const double scaled_length =
        std::sqrt(scaled_x * scaled_x + scaled_y * scaled_y + scaled_z * scaled_z);
    return genesis_sim::host::Vec3{
        scaled_x / scaled_length,
        scaled_y / scaled_length,
        scaled_z / scaled_length,
    };
}

}  // namespace genesis_sim
