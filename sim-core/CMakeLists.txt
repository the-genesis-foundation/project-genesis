cmake_minimum_required(VERSION 3.24)
project(GenesisSimCore VERSION 0.1.0 LANGUAGES CXX)

# Pure C++20 simulation core. Zero Unreal Engine headers, ever (CONTRIBUTING.md).
add_library(genesis_sim STATIC
    src/cube_sphere.cpp
    src/sdf.cpp
    src/planet.cpp
    src/terrain_chunks.cpp
    src/great_circle.cpp
    src/generated/host_enums.cpp
)
target_compile_features(genesis_sim PUBLIC cxx_std_20)
target_include_directories(genesis_sim PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
set_target_properties(genesis_sim PROPERTIES CXX_EXTENSIONS OFF)

# Cross-OS determinism discipline (README section 8: byte-identical fixtures
# across Linux, Windows and macOS): no fast-math, no floating-point contraction.
if(MSVC)
    target_compile_options(genesis_sim PRIVATE /W4 /fp:precise)
else()
    target_compile_options(genesis_sim PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off -fno-fast-math)
endif()

option(GENESIS_SIM_BUILD_TESTS "Build the sim-core native test suite" ON)
if(GENESIS_SIM_BUILD_TESTS)
    include(CTest)
    foreach(test_name test_cube_sphere test_sanitize test_sdf test_planet test_terrain_chunks test_great_circle fuzz_smoke)
        add_executable(${test_name} tests/${test_name}.cpp)
        target_link_libraries(${test_name} PRIVATE genesis_sim)
        # A test function that is defined but never called fails the build
        # instead of silently passing. MSVC has no equivalent diagnostic for
        # anonymous-namespace functions; the CI compiler enforces it.
        if(NOT MSVC)
            target_compile_options(${test_name} PRIVATE -Werror=unused-function)
        endif()
        add_test(NAME ${test_name} COMMAND ${test_name})
    endforeach()

    # The inline sanitizers compile under the includer's floating-point model;
    # this test includes them under fast math to prove they do not depend on it.
    add_executable(test_sanitize_fast_math tests/test_sanitize_fast_math.cpp)
    target_link_libraries(test_sanitize_fast_math PRIVATE genesis_sim)
    if(MSVC)
        target_compile_options(test_sanitize_fast_math PRIVATE /fp:fast)
    else()
        target_compile_options(test_sanitize_fast_math PRIVATE -ffast-math)
    endif()
    add_test(NAME test_sanitize_fast_math COMMAND test_sanitize_fast_math)
endif()
