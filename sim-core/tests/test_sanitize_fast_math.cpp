// The Layer 0 sanitizers are inline in a public header, so they compile under
// each includer's floating-point model, not sim-core's. This test includes
// them under fast math (-ffast-math or /fp:fast), a model an engine module may
// build with, and checks they still catch NaN and infinity. Inputs and results
// are handled as bit patterns because fast-math comparisons against NaN are
// themselves unreliable.

#include "genesis_sim/sanitize.h"

#include <bit>
#include <cstdint>
#include <cstdio>

#include "check.h"

namespace {

constexpr std::uint64_t kQuietNanBits = 0x7FF8000000000000ULL;
constexpr std::uint64_t kPositiveInfinityBits = 0x7FF0000000000000ULL;
constexpr std::uint64_t kNegativeInfinityBits = 0xFFF0000000000000ULL;
constexpr std::uint64_t kPositiveZeroBits = 0x0000000000000000ULL;
constexpr std::uint64_t kMaxDoubleBits = 0x7FEFFFFFFFFFFFFFULL;
constexpr std::uint64_t kLowestDoubleBits = 0xFFEFFFFFFFFFFFFFULL;
constexpr std::uint64_t kMinusTwoBits = 0xC000000000000000ULL;

// Volatile so the compiler cannot see the hostile values at compile time.
volatile std::uint64_t g_quiet_nan = kQuietNanBits;
volatile std::uint64_t g_positive_infinity = kPositiveInfinityBits;
volatile std::uint64_t g_negative_infinity = kNegativeInfinityBits;
volatile std::uint64_t g_minus_two = kMinusTwoBits;

double from_bits(std::uint64_t bits) {
    return std::bit_cast<double>(bits);
}

std::uint64_t to_bits(double value) {
    return std::bit_cast<std::uint64_t>(value);
}

}  // namespace

int main() {
    CHECK(to_bits(genesis_sim::sanitize_finite(from_bits(g_quiet_nan))) == kPositiveZeroBits);
    CHECK(to_bits(genesis_sim::sanitize_finite(from_bits(g_positive_infinity))) == kMaxDoubleBits);
    CHECK(to_bits(genesis_sim::sanitize_finite(from_bits(g_negative_infinity))) == kLowestDoubleBits);
    CHECK(to_bits(genesis_sim::sanitize_finite(from_bits(g_minus_two))) == kMinusTwoBits);

    const genesis_sim::host::Vec3 cleaned = genesis_sim::sanitize_vec3(
        {from_bits(g_quiet_nan), from_bits(g_negative_infinity), from_bits(g_minus_two)});
    CHECK(to_bits(cleaned.x) == kPositiveZeroBits);
    CHECK(to_bits(cleaned.y) == kLowestDoubleBits);
    CHECK(to_bits(cleaned.z) == kMinusTwoBits);

    std::printf("test_sanitize_fast_math: all checks passed\n");
    return 0;
}
