#pragma once

// Minimal check macros for the sim-core native test executables. A failed
// check prints the expression and aborts with a non-zero exit code so CTest
// reports the failure. Deliberately dependency-free: no gtest, keeping the
// sub-3-second build budget from README section 2, rule 7.

#include <cmath>
#include <cstdio>
#include <cstdlib>

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #condition,   \
                         __FILE__, __LINE__);                                \
            std::exit(1);                                                    \
        }                                                                    \
    } while (false)

#define CHECK_NEAR(actual, expected, tolerance)                              \
    do {                                                                     \
        const double actual_value = (actual);                                \
        const double expected_value = (expected);                            \
        if (!(std::fabs(actual_value - expected_value) <= (tolerance))) {    \
            std::fprintf(stderr, "CHECK_NEAR failed: %s = %.17g, expected %s" \
                             " = %.17g (tolerance %.3g) at %s:%d\n",         \
                         #actual, actual_value, #expected, expected_value,   \
                         static_cast<double>(tolerance), __FILE__, __LINE__);\
            std::exit(1);                                                    \
        }                                                                    \
    } while (false)
