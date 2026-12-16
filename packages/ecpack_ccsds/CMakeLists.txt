# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# ecpack_ccsds: ecpack_ccsds, a header-only C++ implementation of CCSDS 121.0-B (Adaptive
# Entropy Coding).
#
# Can be built and installed standalone:
#   cmake -S packages/ecpack_ccsds -B build && cmake --build build && (cd build && ctest)
#   cmake --install build --prefix <prefix>
# and consumed with find_package(ecpack_ccsds) -> target ecpack::ccsds.
#
# ecCodes includes it with add_subdirectory() (see the top-level CMakeLists.txt).

cmake_minimum_required(VERSION 3.18)

# The version is defined in include/ecpack/ccsds/version.h
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/ecpack/ccsds/version.h" ecpack_ccsds_version_line
     REGEX "^#define ECPACK_CCSDS_VERSION[ \t]+\"[0-9]+\\.[0-9]+\\.[0-9]+\"")  # any spaces: clang-format aligns the defines
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" ecpack_ccsds_version "${ecpack_ccsds_version_line}")
if(NOT ecpack_ccsds_version)
  message(FATAL_ERROR "ecpack_ccsds: no version in include/ecpack/ccsds/version.h")
endif()
project(ecpack_ccsds VERSION ${ecpack_ccsds_version} LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
  set(ECPACK_CCSDS_TOP_LEVEL ON)
else()
  set(ECPACK_CCSDS_TOP_LEVEL OFF)
endif()

option(ECPACK_CCSDS_BUILD_TESTS "Build the ecpack_ccsds tests" ${ECPACK_CCSDS_TOP_LEVEL})
option(ECPACK_CCSDS_BUILD_BENCHMARKS "Build the ecpack_ccsds benchmarks (benchmarks/)" OFF)
option(ECPACK_CCSDS_BUILD_FUZZERS "Build the ecpack_ccsds libFuzzer fuzzers (requires Clang)" OFF)
option(ECPACK_CCSDS_INSTALL "Install the ecpack_ccsds headers and CMake package" ${ECPACK_CCSDS_TOP_LEVEL})
# Off by default: the code then runs on every CPU of the architecture. With -march=native the
# binaries run only on CPUs like the build machine: not for packages, nor with a compiler cache
# shared between machines (sccache, ccache), which returns the objects of another CPU
option(ECPACK_CCSDS_NATIVE_ARCH "Optimise for the host CPU (-march=native): faster, but the binaries run only on CPUs like the build machine" OFF)

# libFuzzer + ASan + UBSan instrumentation for the fuzzers and the code they exercise
if(ECPACK_CCSDS_BUILD_FUZZERS)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "ECPACK_CCSDS_BUILD_FUZZERS requires Clang (found ${CMAKE_CXX_COMPILER_ID})")
  endif()
  set(ECPACK_CCSDS_FUZZER_COMPILE_OPTIONS
    -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=undefined -g -O1)
  set(ECPACK_CCSDS_FUZZER_LINK_OPTIONS -fsanitize=fuzzer,address,undefined)
endif()

if(ECPACK_CCSDS_TOP_LEVEL)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

include(GNUInstallDirs)

# Optimisation flags for the coder (tests; ecCodes uses them for its CCSDS accessor): -O3, the
# floating-point options that this compiler needs (cmake/ecpack_ccsdsFloatingPoint.cmake: AUTO, ON or OFF
# per option, with their measured performance impact) and -march=native (ECPACK_CCSDS_NATIVE_ARCH)
include(${PROJECT_SOURCE_DIR}/cmake/ecpack_ccsdsCheckFlags.cmake)
set(ECPACK_CCSDS_ARCH_FLAGS "")
if(ECPACK_CCSDS_NATIVE_ARCH AND NOT CMAKE_CROSSCOMPILING)
  ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_MARCH_NATIVE COMPILE -march=native)
  if(ECPACK_CCSDS_HAVE_MARCH_NATIVE)
    set(ECPACK_CCSDS_ARCH_FLAGS -march=native -mtune=native)
  endif()
endif()
include(${PROJECT_SOURCE_DIR}/cmake/ecpack_ccsdsFloatingPoint.cmake)
ecpack_ccsds_floating_point_flags(${ECPACK_CCSDS_ARCH_FLAGS})
# MSVC has no -O3: /O2 (its highest optimisation level), not in Debug builds: cl refuses it
# together with the runtime checks (/RTC1) that CMake adds there
if(MSVC)
  set(ECPACK_CCSDS_OPT_LEVEL $<$<NOT:$<CONFIG:Debug>>:/O2>)
else()
  set(ECPACK_CCSDS_OPT_LEVEL -O3)
endif()
# -O2 for the tests that compile a user's program optimised; not for MSVC in Debug builds (see above)
set(ECPACK_CCSDS_TEST_OPT_LEVEL $<$<NOT:$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Debug>>>:-O2>)
set(ECPACK_CCSDS_OPT_FLAGS ${ECPACK_CCSDS_OPT_LEVEL} ${ECPACK_CCSDS_FP_FLAGS} ${ECPACK_CCSDS_ARCH_FLAGS})
if(NOT ECPACK_CCSDS_TOP_LEVEL)
  set(ECPACK_CCSDS_OPT_FLAGS ${ECPACK_CCSDS_OPT_FLAGS} PARENT_SCOPE)
  set(ECPACK_CCSDS_FP_SAFETY_FLAGS ${ECPACK_CCSDS_FP_SAFETY_FLAGS} PARENT_SCOPE)
  set(ECPACK_CCSDS_FP_LINK_FLAGS ${ECPACK_CCSDS_FP_LINK_FLAGS} PARENT_SCOPE)
endif()

# --- ecpack::ccsds: the header-only ecpack_ccsds library ---

add_library(ecpack_ccsds INTERFACE)
add_library(ecpack::ccsds ALIAS ecpack_ccsds)
set_target_properties(ecpack_ccsds PROPERTIES EXPORT_NAME ccsds)
target_include_directories(ecpack_ccsds INTERFACE
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(ecpack_ccsds INTERFACE cxx_std_17)
# The parallel coder (threads > 1) uses std::thread: with glibc before 2.34 it needs the thread library
find_package(Threads REQUIRED)
target_link_libraries(ecpack_ccsds INTERFACE Threads::Threads)
# Users get the results of the project's own builds: the floating-point options that this compiler
# needs for correct results (ECPACK_CCSDS_FP_SAFETY_FLAGS; the header code is compiled with the user's
# flags). Not -fno-trapping-math, which only affects the speed.
foreach(ecpack_ccsds_flag IN LISTS ECPACK_CCSDS_FP_SAFETY_FLAGS)
  target_compile_options(ecpack_ccsds INTERFACE $<$<COMPILE_LANGUAGE:CXX>:${ecpack_ccsds_flag}>)
endforeach()
target_link_options(ecpack_ccsds INTERFACE ${ECPACK_CCSDS_FP_LINK_FLAGS})

if(ECPACK_CCSDS_BUILD_TESTS)
  if(ECPACK_CCSDS_TOP_LEVEL)
    enable_testing()
  endif()
  add_subdirectory(tests)
endif()

# --- libFuzzer fuzzers (Clang only; see ECPACK_CCSDS_FUZZER_* options above) ---

if(ECPACK_CCSDS_BUILD_FUZZERS)
  add_subdirectory(tests/fuzz)
endif()

# --- Benchmarks (an overview of the speed; see benchmarks/) ---

if(ECPACK_CCSDS_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()

# --- Installation ---

if(ECPACK_CCSDS_INSTALL)
  include(CMakePackageConfigHelpers)
  set(ECPACK_CCSDS_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/ecpack_ccsds)

  install(DIRECTORY include/ecpack DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  install(TARGETS ecpack_ccsds EXPORT ecpack_ccsdsTargets)
  install(EXPORT ecpack_ccsdsTargets NAMESPACE ecpack:: DESTINATION ${ECPACK_CCSDS_CMAKE_DIR})

  configure_package_config_file(cmake/ecpack_ccsdsConfig.cmake.in
    ${PROJECT_BINARY_DIR}/ecpack_ccsdsConfig.cmake
    INSTALL_DESTINATION ${ECPACK_CCSDS_CMAKE_DIR})
  write_basic_package_version_file(${PROJECT_BINARY_DIR}/ecpack_ccsdsConfigVersion.cmake
    COMPATIBILITY SameMinorVersion  # before 1.0.0 a new minor version may change the interface
    ARCH_INDEPENDENT)
  install(FILES
    ${PROJECT_BINARY_DIR}/ecpack_ccsdsConfig.cmake
    ${PROJECT_BINARY_DIR}/ecpack_ccsdsConfigVersion.cmake
    DESTINATION ${ECPACK_CCSDS_CMAKE_DIR})
  install(FILES LICENSE CHANGELOG.md README.md DESTINATION ${CMAKE_INSTALL_DOCDIR})
endif()
