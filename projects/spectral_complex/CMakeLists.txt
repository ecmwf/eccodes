# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# spectral_complex: GRIB spectral complex packing (spherical harmonics coefficients: an unpacked
# sub-truncation and simple packing of the other coefficients, scaled with a laplacian operator).
# It uses simple_packing (projects/simple_packing) for the simple packing of the scaled coefficients.
#
# Can be built and installed standalone:
#   cmake -S projects/spectral_complex -B build && cmake --build build && ctest --test-dir build
#   cmake --install build --prefix <prefix>
# and consumed with find_package(spectral_complex) -> target spectral_complex::spectral_complex.
#
# ecCodes includes it with add_subdirectory() (see the top-level CMakeLists.txt).

cmake_minimum_required(VERSION 3.19)

# The version is defined in include/spectral_complex/version.h
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/spectral_complex/version.h" spectral_complex_version_line
     REGEX "^#define SPECTRAL_COMPLEX_VERSION[ \t]+\"[0-9]+\\.[0-9]+\\.[0-9]+\"")  # any spaces: clang-format aligns the defines
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" spectral_complex_version "${spectral_complex_version_line}")
if(NOT spectral_complex_version)
  message(FATAL_ERROR "spectral_complex: no version in include/spectral_complex/version.h")
endif()
project(spectral_complex VERSION ${spectral_complex_version} LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
  set(SPECTRAL_COMPLEX_TOP_LEVEL ON)
else()
  set(SPECTRAL_COMPLEX_TOP_LEVEL OFF)
endif()

option(SPECTRAL_COMPLEX_BUILD_FUZZERS "Build the spectral_complex libFuzzer fuzzers (requires Clang)" OFF)
# The fuzzers instrument the library, which the tests and benchmarks then cannot link: they are
# off by default with the fuzzers
if(SPECTRAL_COMPLEX_BUILD_FUZZERS)
  set(SPECTRAL_COMPLEX_DEFAULT_TESTS OFF)
else()
  set(SPECTRAL_COMPLEX_DEFAULT_TESTS ${SPECTRAL_COMPLEX_TOP_LEVEL})
endif()
option(SPECTRAL_COMPLEX_BUILD_TESTS "Build the spectral_complex tests" ${SPECTRAL_COMPLEX_DEFAULT_TESTS})
option(SPECTRAL_COMPLEX_BUILD_BENCHMARKS "Build the spectral_complex benchmarks (benchmarks/)" OFF)
option(SPECTRAL_COMPLEX_INSTALL "Install the spectral_complex library, headers and CMake package" ${SPECTRAL_COMPLEX_TOP_LEVEL})
# Off by default: the code then runs on every CPU of the architecture. With -march=native the
# binaries run only on CPUs like the build machine: not for packages, nor with a compiler cache
# shared between machines (sccache, ccache), which returns the objects of another CPU
option(SPECTRAL_COMPLEX_NATIVE_ARCH "Optimise for the host CPU (-march=native): faster, but the binaries run only on CPUs like the build machine" OFF)

# libFuzzer + ASan + UBSan instrumentation for the fuzzers and the library code they exercise
if(SPECTRAL_COMPLEX_BUILD_FUZZERS)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "SPECTRAL_COMPLEX_BUILD_FUZZERS requires Clang (found ${CMAKE_CXX_COMPILER_ID})")
  endif()
  if(SPECTRAL_COMPLEX_BUILD_TESTS OR SPECTRAL_COMPLEX_BUILD_BENCHMARKS)
    message(FATAL_ERROR "SPECTRAL_COMPLEX_BUILD_FUZZERS needs SPECTRAL_COMPLEX_BUILD_TESTS=OFF and SPECTRAL_COMPLEX_BUILD_BENCHMARKS=OFF: "
                        "the instrumented library cannot be linked into the tests and benchmarks")
  endif()
  set(SPECTRAL_COMPLEX_FUZZER_COMPILE_OPTIONS -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=undefined -g -O1)
  set(SPECTRAL_COMPLEX_FUZZER_LINK_OPTIONS -fsanitize=fuzzer,address,undefined)
endif()

if(SPECTRAL_COMPLEX_TOP_LEVEL)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

include(GNUInstallDirs)

# --- simple_packing: the simple packing of the scaled coefficients ---
# In ecCodes the target already exists (projects/simple_packing is added first). Standalone: an
# installed simple_packing, else the copy next to this project (installed with this project if
# SPECTRAL_COMPLEX_INSTALL is on).
set(SPECTRAL_COMPLEX_BUNDLED_SIMPLE_PACKING OFF)
if(NOT TARGET simple_packing::simple_packing)
  find_package(simple_packing 0.0 QUIET)
  if(NOT simple_packing_FOUND)
    if(NOT EXISTS ${PROJECT_SOURCE_DIR}/../simple_packing/CMakeLists.txt)
      message(FATAL_ERROR "spectral_complex needs simple_packing: install it or build next to projects/simple_packing")
    endif()
    set(SIMPLE_PACKING_BUILD_TESTS OFF)
    set(SIMPLE_PACKING_INSTALL ${SPECTRAL_COMPLEX_INSTALL})
    set(SIMPLE_PACKING_NATIVE_ARCH ${SPECTRAL_COMPLEX_NATIVE_ARCH})
    add_subdirectory(${PROJECT_SOURCE_DIR}/../simple_packing ${PROJECT_BINARY_DIR}/simple_packing)
    set(SPECTRAL_COMPLEX_BUNDLED_SIMPLE_PACKING ON)
  endif()
endif()

# Optimisation flags for the packing loops (also used for the tests): -O3, the floating-point
# options that this compiler needs (cmake/spectral_complexFloatingPoint.cmake: AUTO, ON or OFF per
# option) and -march=native (SPECTRAL_COMPLEX_NATIVE_ARCH)
include(CheckCXXCompilerFlag)
set(SPECTRAL_COMPLEX_ARCH_FLAGS "")
if(SPECTRAL_COMPLEX_NATIVE_ARCH AND NOT CMAKE_CROSSCOMPILING)
  check_cxx_compiler_flag("-march=native" SPECTRAL_COMPLEX_HAVE_MARCH_NATIVE)
  if(SPECTRAL_COMPLEX_HAVE_MARCH_NATIVE)
    set(SPECTRAL_COMPLEX_ARCH_FLAGS -march=native -mtune=native)
  endif()
endif()
include(${PROJECT_SOURCE_DIR}/cmake/spectral_complexFloatingPoint.cmake)
spectral_complex_floating_point_flags(${SPECTRAL_COMPLEX_ARCH_FLAGS})
# MSVC has no -O3: /O2 (its highest optimisation level)
if(MSVC)
  set(SPECTRAL_COMPLEX_OPT_LEVEL /O2)
else()
  set(SPECTRAL_COMPLEX_OPT_LEVEL -O3)
endif()
set(SPECTRAL_COMPLEX_OPT_FLAGS ${SPECTRAL_COMPLEX_OPT_LEVEL} ${SPECTRAL_COMPLEX_FP_FLAGS} ${SPECTRAL_COMPLEX_ARCH_FLAGS})
if(NOT SPECTRAL_COMPLEX_TOP_LEVEL)
  set(SPECTRAL_COMPLEX_OPT_FLAGS ${SPECTRAL_COMPLEX_OPT_FLAGS} PARENT_SCOPE)
  set(SPECTRAL_COMPLEX_FP_SAFETY_FLAGS ${SPECTRAL_COMPLEX_FP_SAFETY_FLAGS} PARENT_SCOPE)
  set(SPECTRAL_COMPLEX_FP_LINK_FLAGS ${SPECTRAL_COMPLEX_FP_LINK_FLAGS} PARENT_SCOPE)
endif()

# --- spectral_complex::headers: the public headers ---

add_library(spectral_complex_headers INTERFACE)
add_library(spectral_complex::headers ALIAS spectral_complex_headers)
set_target_properties(spectral_complex_headers PROPERTIES EXPORT_NAME headers)
target_include_directories(spectral_complex_headers INTERFACE
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(spectral_complex_headers INTERFACE cxx_std_17)
target_link_libraries(spectral_complex_headers INTERFACE simple_packing::headers)
# Users get the results of the project's own builds: the floating-point options that this compiler
# needs for correct results (SPECTRAL_COMPLEX_FP_SAFETY_FLAGS; the header code is compiled with the
# user's flags). Not -fno-trapping-math, which only affects the speed.
foreach(sc_flag IN LISTS SPECTRAL_COMPLEX_FP_SAFETY_FLAGS)
  target_compile_options(spectral_complex_headers INTERFACE $<$<COMPILE_LANGUAGE:CXX>:${sc_flag}>)
endforeach()
target_link_options(spectral_complex_headers INTERFACE ${SPECTRAL_COMPLEX_FP_LINK_FLAGS})

# --- Compiled sources: an object library, so that ecCodes can embed them ---

add_library(spectral_complex_objects OBJECT
  src/Float.cc
  src/Operator.cc
  src/OptimalOperator.cc)
target_link_libraries(spectral_complex_objects PUBLIC spectral_complex_headers)
set_target_properties(spectral_complex_objects PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_options(spectral_complex_objects PRIVATE ${SPECTRAL_COMPLEX_OPT_FLAGS})
target_compile_definitions(spectral_complex_objects PRIVATE NDEBUG)

if(SPECTRAL_COMPLEX_BUILD_FUZZERS)
  # The fuzzers need the library itself instrumented (they are built standalone, with the
  # tests switched off, since the instrumented objects cannot be linked uninstrumented)
  target_compile_options(spectral_complex_objects PRIVATE ${SPECTRAL_COMPLEX_FUZZER_COMPILE_OPTIONS})
endif()

# --- spectral_complex::spectral_complex: the library ---

add_library(spectral_complex STATIC $<TARGET_OBJECTS:spectral_complex_objects>)
add_library(spectral_complex::spectral_complex ALIAS spectral_complex)
target_link_libraries(spectral_complex PUBLIC spectral_complex_headers simple_packing::simple_packing)

# --- The frozen copy of legacy ecCodes (tests/legacy_reference.cc), the reference of the tests, fuzzers
# and benchmarks: compiled with fixed floating-point options, independent of the SPECTRAL_COMPLEX_* options
# and after the user's flags, so that the tests detect when the library loses its protection ---

if(SPECTRAL_COMPLEX_BUILD_TESTS OR SPECTRAL_COMPLEX_BUILD_FUZZERS OR SPECTRAL_COMPLEX_BUILD_BENCHMARKS)
  set(SPECTRAL_COMPLEX_REFERENCE_FLAGS "")
  foreach(sc_flag -fno-fast-math -ffp-contract=off)
    string(MAKE_C_IDENTIFIER "SPECTRAL_COMPLEX_REFERENCE_HAVE${sc_flag}" sc_var)
    check_cxx_compiler_flag(${sc_flag} ${sc_var})
    if(${sc_var})
      list(APPEND SPECTRAL_COMPLEX_REFERENCE_FLAGS ${sc_flag})
    endif()
  endforeach()
  add_library(spectral_complex_legacy_reference OBJECT tests/legacy_reference.cc)
  target_link_libraries(spectral_complex_legacy_reference PUBLIC simple_packing::headers)
  target_include_directories(spectral_complex_legacy_reference PUBLIC ${PROJECT_SOURCE_DIR}/tests)
  target_compile_options(spectral_complex_legacy_reference PRIVATE -O2 ${SPECTRAL_COMPLEX_REFERENCE_FLAGS})
  if(SPECTRAL_COMPLEX_BUILD_FUZZERS)
    target_compile_options(spectral_complex_legacy_reference PRIVATE ${SPECTRAL_COMPLEX_FUZZER_COMPILE_OPTIONS})
  endif()
endif()

if(SPECTRAL_COMPLEX_BUILD_TESTS)
  if(SPECTRAL_COMPLEX_TOP_LEVEL)
    enable_testing()
  endif()
  add_subdirectory(tests)
endif()

# --- libFuzzer fuzzers (Clang only; see SPECTRAL_COMPLEX_FUZZER_* options above) ---

if(SPECTRAL_COMPLEX_BUILD_FUZZERS)
  add_subdirectory(tests/fuzz)
endif()

# --- Benchmarks (an overview of the speed; see benchmarks/) ---

if(SPECTRAL_COMPLEX_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()

# --- Installation ---

if(SPECTRAL_COMPLEX_INSTALL)
  include(CMakePackageConfigHelpers)
  set(SPECTRAL_COMPLEX_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/spectral_complex)

  install(DIRECTORY include/spectral_complex DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  install(TARGETS spectral_complex_headers spectral_complex EXPORT spectral_complexTargets
          ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
  install(EXPORT spectral_complexTargets NAMESPACE spectral_complex:: DESTINATION ${SPECTRAL_COMPLEX_CMAKE_DIR})

  configure_package_config_file(cmake/spectral_complexConfig.cmake.in
    ${PROJECT_BINARY_DIR}/spectral_complexConfig.cmake
    INSTALL_DESTINATION ${SPECTRAL_COMPLEX_CMAKE_DIR})
  write_basic_package_version_file(${PROJECT_BINARY_DIR}/spectral_complexConfigVersion.cmake
    COMPATIBILITY SameMinorVersion)  # before 1.0.0 a new minor version may change the interface
  install(FILES
    ${PROJECT_BINARY_DIR}/spectral_complexConfig.cmake
    ${PROJECT_BINARY_DIR}/spectral_complexConfigVersion.cmake
    DESTINATION ${SPECTRAL_COMPLEX_CMAKE_DIR})
  install(FILES LICENSE CHANGELOG.md README.md docs/laplacian_operator.md DESTINATION ${CMAKE_INSTALL_DOCDIR})
endif()
