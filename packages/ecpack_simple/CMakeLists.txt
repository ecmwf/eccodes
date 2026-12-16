# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# ecpack_simple: GRIB simple packing (fixed-width bit packing of scaled values) with
# optimisers that choose the packing parameters (bits per value, binary and decimal scale
# factors, reference value).
#
# Can be built and installed standalone:
#   cmake -S packages/ecpack_simple -B build && cmake --build build && (cd build && ctest)
#   cmake --install build --prefix <prefix>
# and consumed with find_package(ecpack_simple) -> target ecpack::simple.
#
# ecCodes includes it with add_subdirectory() (see the top-level CMakeLists.txt).

cmake_minimum_required(VERSION 3.18)

# The version is defined in include/ecpack/simple/version.h
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/ecpack/simple/version.h" ecpack_simple_version_line
     REGEX "^#define ECPACK_SIMPLE_VERSION[ \t]+\"[0-9]+\\.[0-9]+\\.[0-9]+\"")  # any spaces: clang-format aligns the defines
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" ecpack_simple_version "${ecpack_simple_version_line}")
if(NOT ecpack_simple_version)
  message(FATAL_ERROR "ecpack_simple: no version in include/ecpack/simple/version.h")
endif()
project(ecpack_simple VERSION ${ecpack_simple_version} LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
  set(ECPACK_SIMPLE_TOP_LEVEL ON)
else()
  set(ECPACK_SIMPLE_TOP_LEVEL OFF)
endif()

option(ECPACK_SIMPLE_BUILD_FUZZERS "Build the ecpack_simple libFuzzer fuzzers (requires Clang)" OFF)
# The fuzzers instrument the library, which the tests and benchmarks then cannot link: they are
# off by default with the fuzzers
if(ECPACK_SIMPLE_BUILD_FUZZERS)
  set(ECPACK_SIMPLE_DEFAULT_TESTS OFF)
else()
  set(ECPACK_SIMPLE_DEFAULT_TESTS ${ECPACK_SIMPLE_TOP_LEVEL})
endif()
option(ECPACK_SIMPLE_BUILD_TESTS "Build the ecpack_simple tests" ${ECPACK_SIMPLE_DEFAULT_TESTS})
option(ECPACK_SIMPLE_BUILD_BENCHMARKS "Build the ecpack_simple benchmarks (benchmarks/)" OFF)
option(ECPACK_SIMPLE_INSTALL "Install the ecpack_simple library, headers and CMake package" ${ECPACK_SIMPLE_TOP_LEVEL})
# Off by default: the code then runs on every CPU of the architecture. With -march=native the
# binaries run only on CPUs like the build machine: not for packages, nor with a compiler cache
# shared between machines (sccache, ccache), which returns the objects of another CPU
option(ECPACK_SIMPLE_NATIVE_ARCH "Optimise for the host CPU (-march=native): faster, but the binaries run only on CPUs like the build machine" OFF)

# libFuzzer + ASan + UBSan instrumentation for the fuzzers and the library code they exercise
if(ECPACK_SIMPLE_BUILD_FUZZERS)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "ECPACK_SIMPLE_BUILD_FUZZERS requires Clang (found ${CMAKE_CXX_COMPILER_ID})")
  endif()
  if(ECPACK_SIMPLE_BUILD_TESTS OR ECPACK_SIMPLE_BUILD_BENCHMARKS)
    message(FATAL_ERROR "ECPACK_SIMPLE_BUILD_FUZZERS needs ECPACK_SIMPLE_BUILD_TESTS=OFF and ECPACK_SIMPLE_BUILD_BENCHMARKS=OFF: "
                        "the instrumented library cannot be linked into the tests and benchmarks")
  endif()
  set(ECPACK_SIMPLE_FUZZER_COMPILE_OPTIONS -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=undefined -g -O1)
  set(ECPACK_SIMPLE_FUZZER_LINK_OPTIONS -fsanitize=fuzzer,address,undefined)
endif()

if(ECPACK_SIMPLE_TOP_LEVEL)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

include(GNUInstallDirs)

# Optimisation flags for the packing loops (also used for the tests): -O3, the floating-point
# options that this compiler needs (cmake/ecpack_simpleFloatingPoint.cmake: AUTO, ON or OFF per
# option, with their measured performance impact) and -march=native (ECPACK_SIMPLE_NATIVE_ARCH)
include(${PROJECT_SOURCE_DIR}/cmake/ecpack_simpleCheckFlags.cmake)
set(ECPACK_SIMPLE_ARCH_FLAGS "")
if(ECPACK_SIMPLE_NATIVE_ARCH AND NOT CMAKE_CROSSCOMPILING)
  ecpack_simple_check_flags(ECPACK_SIMPLE_HAVE_MARCH_NATIVE COMPILE -march=native)
  if(ECPACK_SIMPLE_HAVE_MARCH_NATIVE)
    set(ECPACK_SIMPLE_ARCH_FLAGS -march=native -mtune=native)
  endif()
endif()
include(${PROJECT_SOURCE_DIR}/cmake/ecpack_simpleFloatingPoint.cmake)
ecpack_simple_floating_point_flags(${ECPACK_SIMPLE_ARCH_FLAGS})
# MSVC has no -O3: /O2 (its highest optimisation level), not in Debug builds: cl refuses it
# together with the runtime checks (/RTC1) that CMake adds there
if(MSVC)
  set(ECPACK_SIMPLE_OPT_LEVEL $<$<NOT:$<CONFIG:Debug>>:/O2>)
else()
  set(ECPACK_SIMPLE_OPT_LEVEL -O3)
endif()
# -O2 for the tests that compile a user's program optimised; not for MSVC in Debug builds (see above)
set(ECPACK_SIMPLE_TEST_OPT_LEVEL $<$<NOT:$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Debug>>>:-O2>)
set(ECPACK_SIMPLE_OPT_FLAGS ${ECPACK_SIMPLE_OPT_LEVEL} ${ECPACK_SIMPLE_FP_FLAGS} ${ECPACK_SIMPLE_ARCH_FLAGS})
if(NOT ECPACK_SIMPLE_TOP_LEVEL)
  set(ECPACK_SIMPLE_OPT_FLAGS ${ECPACK_SIMPLE_OPT_FLAGS} PARENT_SCOPE)
  set(ECPACK_SIMPLE_FP_SAFETY_FLAGS ${ECPACK_SIMPLE_FP_SAFETY_FLAGS} PARENT_SCOPE)
  set(ECPACK_SIMPLE_FP_LINK_FLAGS ${ECPACK_SIMPLE_FP_LINK_FLAGS} PARENT_SCOPE)
endif()

# --- ecpack::simple_headers: the public headers ---

add_library(ecpack_simple_headers INTERFACE)
add_library(ecpack::simple_headers ALIAS ecpack_simple_headers)
set_target_properties(ecpack_simple_headers PROPERTIES EXPORT_NAME simple_headers)
target_include_directories(ecpack_simple_headers INTERFACE
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(ecpack_simple_headers INTERFACE cxx_std_17)
# Users get the results of the project's own builds: the floating-point options that this compiler
# needs for correct results (ECPACK_SIMPLE_FP_SAFETY_FLAGS; the header code is compiled with the
# user's flags). Not -fno-trapping-math, which only affects the speed.
foreach(ecpack_simple_flag IN LISTS ECPACK_SIMPLE_FP_SAFETY_FLAGS)
  target_compile_options(ecpack_simple_headers INTERFACE $<$<COMPILE_LANGUAGE:CXX>:${ecpack_simple_flag}>)
endforeach()
target_link_options(ecpack_simple_headers INTERFACE ${ECPACK_SIMPLE_FP_LINK_FLAGS})

# --- Compiled sources: an object library, so that ecCodes can embed them ---

add_library(ecpack_simple_objects OBJECT
  src/Utils.cc
  src/optimizer/BinDecOptimizer.cc)
target_link_libraries(ecpack_simple_objects PUBLIC ecpack_simple_headers)
set_target_properties(ecpack_simple_objects PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_options(ecpack_simple_objects PRIVATE ${ECPACK_SIMPLE_OPT_FLAGS})
target_compile_definitions(ecpack_simple_objects PRIVATE NDEBUG)

if(ECPACK_SIMPLE_BUILD_FUZZERS)
  # The fuzzers need the library itself instrumented (they are built standalone, with the
  # tests switched off, since the instrumented objects cannot be linked uninstrumented)
  target_compile_options(ecpack_simple_objects PRIVATE ${ECPACK_SIMPLE_FUZZER_COMPILE_OPTIONS})
endif()

# --- ecpack::simple: the library ---

add_library(ecpack_simple STATIC $<TARGET_OBJECTS:ecpack_simple_objects>)
add_library(ecpack::simple ALIAS ecpack_simple)
set_target_properties(ecpack_simple PROPERTIES EXPORT_NAME simple)
target_link_libraries(ecpack_simple PUBLIC ecpack_simple_headers)

if(ECPACK_SIMPLE_BUILD_TESTS)
  if(ECPACK_SIMPLE_TOP_LEVEL)
    enable_testing()
  endif()
  add_subdirectory(tests)
endif()

# --- libFuzzer fuzzers (Clang only; see ECPACK_SIMPLE_FUZZER_* options above) ---

if(ECPACK_SIMPLE_BUILD_FUZZERS)
  add_subdirectory(tests/fuzz)
endif()

# --- Benchmarks (an overview of the speed; see benchmarks/) ---

if(ECPACK_SIMPLE_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()

# --- Installation ---

if(ECPACK_SIMPLE_INSTALL)
  include(CMakePackageConfigHelpers)
  set(ECPACK_SIMPLE_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/ecpack_simple)

  install(DIRECTORY include/ecpack DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  install(TARGETS ecpack_simple_headers ecpack_simple EXPORT ecpack_simpleTargets
          ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
  install(EXPORT ecpack_simpleTargets NAMESPACE ecpack:: DESTINATION ${ECPACK_SIMPLE_CMAKE_DIR})

  configure_package_config_file(cmake/ecpack_simpleConfig.cmake.in
    ${PROJECT_BINARY_DIR}/ecpack_simpleConfig.cmake
    INSTALL_DESTINATION ${ECPACK_SIMPLE_CMAKE_DIR})
  write_basic_package_version_file(${PROJECT_BINARY_DIR}/ecpack_simpleConfigVersion.cmake
    COMPATIBILITY SameMinorVersion)  # before 1.0.0 a new minor version may change the interface
  install(FILES
    ${PROJECT_BINARY_DIR}/ecpack_simpleConfig.cmake
    ${PROJECT_BINARY_DIR}/ecpack_simpleConfigVersion.cmake
    DESTINATION ${ECPACK_SIMPLE_CMAKE_DIR})
  install(FILES LICENSE CHANGELOG.md README.md DESTINATION ${CMAKE_INSTALL_DOCDIR})
endif()
