# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# ecpack_spectral_complex: GRIB spectral complex packing (spherical harmonics coefficients: an unpacked
# sub-truncation and simple packing of the other coefficients, scaled with a laplacian operator).
# It uses ecpack_simple (packages/ecpack_simple) for the simple packing of the scaled coefficients.
#
# Can be built and installed standalone:
#   cmake -S packages/ecpack_spectral_complex -B build && cmake --build build && (cd build && ctest)
#   cmake --install build --prefix <prefix>
# and consumed with find_package(ecpack_spectral_complex) -> target ecpack::spectral_complex.
#
# ecCodes includes it with add_subdirectory() (see the top-level CMakeLists.txt).

cmake_minimum_required(VERSION 3.18)

# The version is defined in include/ecpack/spectral_complex/version.h
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/include/ecpack/spectral_complex/version.h" ecpack_spectral_complex_version_line
     REGEX "^#define ECPACK_SPECTRAL_COMPLEX_VERSION[ \t]+\"[0-9]+\\.[0-9]+\\.[0-9]+\"")  # any spaces: clang-format aligns the defines
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" ecpack_spectral_complex_version "${ecpack_spectral_complex_version_line}")
if(NOT ecpack_spectral_complex_version)
  message(FATAL_ERROR "ecpack_spectral_complex: no version in include/ecpack/spectral_complex/version.h")
endif()
project(ecpack_spectral_complex VERSION ${ecpack_spectral_complex_version} LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
  set(ECPACK_SPECTRAL_COMPLEX_TOP_LEVEL ON)
else()
  set(ECPACK_SPECTRAL_COMPLEX_TOP_LEVEL OFF)
endif()

option(ECPACK_SPECTRAL_COMPLEX_BUILD_FUZZERS "Build the ecpack_spectral_complex libFuzzer fuzzers (requires Clang)" OFF)
# The fuzzers instrument the library, which the tests and benchmarks then cannot link: they are
# off by default with the fuzzers
if(ECPACK_SPECTRAL_COMPLEX_BUILD_FUZZERS)
  set(ECPACK_SPECTRAL_COMPLEX_DEFAULT_TESTS OFF)
else()
  set(ECPACK_SPECTRAL_COMPLEX_DEFAULT_TESTS ${ECPACK_SPECTRAL_COMPLEX_TOP_LEVEL})
endif()
option(ECPACK_SPECTRAL_COMPLEX_BUILD_TESTS "Build the ecpack_spectral_complex tests" ${ECPACK_SPECTRAL_COMPLEX_DEFAULT_TESTS})
option(ECPACK_SPECTRAL_COMPLEX_BUILD_BENCHMARKS "Build the ecpack_spectral_complex benchmarks (benchmarks/)" OFF)
option(ECPACK_SPECTRAL_COMPLEX_INSTALL "Install the ecpack_spectral_complex library, headers and CMake package" ${ECPACK_SPECTRAL_COMPLEX_TOP_LEVEL})
# Off by default: the code then runs on every CPU of the architecture. With -march=native the
# binaries run only on CPUs like the build machine: not for packages, nor with a compiler cache
# shared between machines (sccache, ccache), which returns the objects of another CPU
option(ECPACK_SPECTRAL_COMPLEX_NATIVE_ARCH "Optimise for the host CPU (-march=native): faster, but the binaries run only on CPUs like the build machine" OFF)

# libFuzzer + ASan + UBSan instrumentation for the fuzzers and the library code they exercise
if(ECPACK_SPECTRAL_COMPLEX_BUILD_FUZZERS)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    message(FATAL_ERROR "ECPACK_SPECTRAL_COMPLEX_BUILD_FUZZERS requires Clang (found ${CMAKE_CXX_COMPILER_ID})")
  endif()
  if(ECPACK_SPECTRAL_COMPLEX_BUILD_TESTS OR ECPACK_SPECTRAL_COMPLEX_BUILD_BENCHMARKS)
    message(FATAL_ERROR "ECPACK_SPECTRAL_COMPLEX_BUILD_FUZZERS needs ECPACK_SPECTRAL_COMPLEX_BUILD_TESTS=OFF and ECPACK_SPECTRAL_COMPLEX_BUILD_BENCHMARKS=OFF: "
                        "the instrumented library cannot be linked into the tests and benchmarks")
  endif()
  set(ECPACK_SPECTRAL_COMPLEX_FUZZER_COMPILE_OPTIONS -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=undefined -g -O1)
  set(ECPACK_SPECTRAL_COMPLEX_FUZZER_LINK_OPTIONS -fsanitize=fuzzer,address,undefined)
endif()

if(ECPACK_SPECTRAL_COMPLEX_TOP_LEVEL)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

include(GNUInstallDirs)

# --- ecpack_simple: the simple packing of the scaled coefficients ---
# In ecCodes the target already exists (packages/ecpack_simple is added first). Standalone: an
# installed ecpack_simple, else the copy next to this project (installed with this project if
# ECPACK_SPECTRAL_COMPLEX_INSTALL is on).
set(ECPACK_SPECTRAL_COMPLEX_BUNDLED_ECPACK_SIMPLE OFF)
if(NOT TARGET ecpack::simple)
  find_package(ecpack_simple 0.0 QUIET)
  if(NOT ecpack_simple_FOUND)
    if(NOT EXISTS ${PROJECT_SOURCE_DIR}/../ecpack_simple/CMakeLists.txt)
      message(FATAL_ERROR "ecpack_spectral_complex needs ecpack_simple: install it or build next to packages/ecpack_simple")
    endif()
    set(ECPACK_SIMPLE_BUILD_TESTS OFF)
    set(ECPACK_SIMPLE_INSTALL ${ECPACK_SPECTRAL_COMPLEX_INSTALL})
    set(ECPACK_SIMPLE_NATIVE_ARCH ${ECPACK_SPECTRAL_COMPLEX_NATIVE_ARCH})
    add_subdirectory(${PROJECT_SOURCE_DIR}/../ecpack_simple ${PROJECT_BINARY_DIR}/ecpack_simple)
    set(ECPACK_SPECTRAL_COMPLEX_BUNDLED_ECPACK_SIMPLE ON)
  endif()
endif()

# Optimisation flags for the packing loops (also used for the tests): -O3, the floating-point
# options that this compiler needs (cmake/ecpack_spectral_complexFloatingPoint.cmake: AUTO, ON or OFF per
# option) and -march=native (ECPACK_SPECTRAL_COMPLEX_NATIVE_ARCH)
include(${PROJECT_SOURCE_DIR}/cmake/ecpack_spectral_complexCheckFlags.cmake)
set(ECPACK_SPECTRAL_COMPLEX_ARCH_FLAGS "")
if(ECPACK_SPECTRAL_COMPLEX_NATIVE_ARCH AND NOT CMAKE_CROSSCOMPILING)
  ecpack_spectral_complex_check_flags(ECPACK_SPECTRAL_COMPLEX_HAVE_MARCH_NATIVE COMPILE -march=native)
  if(ECPACK_SPECTRAL_COMPLEX_HAVE_MARCH_NATIVE)
    set(ECPACK_SPECTRAL_COMPLEX_ARCH_FLAGS -march=native -mtune=native)
  endif()
endif()
include(${PROJECT_SOURCE_DIR}/cmake/ecpack_spectral_complexFloatingPoint.cmake)
ecpack_spectral_complex_floating_point_flags(${ECPACK_SPECTRAL_COMPLEX_ARCH_FLAGS})
# MSVC has no -O3: /O2 (its highest optimisation level), not in Debug builds: cl refuses it
# together with the runtime checks (/RTC1) that CMake adds there
if(MSVC)
  set(ECPACK_SPECTRAL_COMPLEX_OPT_LEVEL $<$<NOT:$<CONFIG:Debug>>:/O2>)
else()
  set(ECPACK_SPECTRAL_COMPLEX_OPT_LEVEL -O3)
endif()
# -O2 for the tests that compile a user's program optimised; not for MSVC in Debug builds (see above)
set(ECPACK_SPECTRAL_COMPLEX_TEST_OPT_LEVEL $<$<NOT:$<AND:$<CXX_COMPILER_ID:MSVC>,$<CONFIG:Debug>>>:-O2>)
set(ECPACK_SPECTRAL_COMPLEX_OPT_FLAGS ${ECPACK_SPECTRAL_COMPLEX_OPT_LEVEL} ${ECPACK_SPECTRAL_COMPLEX_FP_FLAGS} ${ECPACK_SPECTRAL_COMPLEX_ARCH_FLAGS})
if(NOT ECPACK_SPECTRAL_COMPLEX_TOP_LEVEL)
  set(ECPACK_SPECTRAL_COMPLEX_OPT_FLAGS ${ECPACK_SPECTRAL_COMPLEX_OPT_FLAGS} PARENT_SCOPE)
  set(ECPACK_SPECTRAL_COMPLEX_FP_SAFETY_FLAGS ${ECPACK_SPECTRAL_COMPLEX_FP_SAFETY_FLAGS} PARENT_SCOPE)
  set(ECPACK_SPECTRAL_COMPLEX_FP_LINK_FLAGS ${ECPACK_SPECTRAL_COMPLEX_FP_LINK_FLAGS} PARENT_SCOPE)
endif()

# --- ecpack::spectral_complex_headers: the public headers ---

add_library(ecpack_spectral_complex_headers INTERFACE)
add_library(ecpack::spectral_complex_headers ALIAS ecpack_spectral_complex_headers)
set_target_properties(ecpack_spectral_complex_headers PROPERTIES EXPORT_NAME spectral_complex_headers)
target_include_directories(ecpack_spectral_complex_headers INTERFACE
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(ecpack_spectral_complex_headers INTERFACE cxx_std_17)
target_link_libraries(ecpack_spectral_complex_headers INTERFACE ecpack::simple_headers)
# Users get the results of the project's own builds: the floating-point options that this compiler
# needs for correct results (ECPACK_SPECTRAL_COMPLEX_FP_SAFETY_FLAGS; the header code is compiled with the
# user's flags). Not -fno-trapping-math, which only affects the speed.
foreach(ecpack_spectral_complex_flag IN LISTS ECPACK_SPECTRAL_COMPLEX_FP_SAFETY_FLAGS)
  target_compile_options(ecpack_spectral_complex_headers INTERFACE $<$<COMPILE_LANGUAGE:CXX>:${ecpack_spectral_complex_flag}>)
endforeach()
target_link_options(ecpack_spectral_complex_headers INTERFACE ${ECPACK_SPECTRAL_COMPLEX_FP_LINK_FLAGS})

# --- Compiled sources: an object library, so that ecCodes can embed them ---

add_library(ecpack_spectral_complex_objects OBJECT
  src/Float.cc
  src/Operator.cc
  src/OptimalOperator.cc)
target_link_libraries(ecpack_spectral_complex_objects PUBLIC ecpack_spectral_complex_headers)
set_target_properties(ecpack_spectral_complex_objects PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_options(ecpack_spectral_complex_objects PRIVATE ${ECPACK_SPECTRAL_COMPLEX_OPT_FLAGS})
target_compile_definitions(ecpack_spectral_complex_objects PRIVATE NDEBUG)

if(ECPACK_SPECTRAL_COMPLEX_BUILD_FUZZERS)
  # The fuzzers need the library itself instrumented (they are built standalone, with the
  # tests switched off, since the instrumented objects cannot be linked uninstrumented)
  target_compile_options(ecpack_spectral_complex_objects PRIVATE ${ECPACK_SPECTRAL_COMPLEX_FUZZER_COMPILE_OPTIONS})
endif()

# --- ecpack::spectral_complex: the library ---

add_library(ecpack_spectral_complex STATIC $<TARGET_OBJECTS:ecpack_spectral_complex_objects>)
add_library(ecpack::spectral_complex ALIAS ecpack_spectral_complex)
set_target_properties(ecpack_spectral_complex PROPERTIES EXPORT_NAME spectral_complex)
target_link_libraries(ecpack_spectral_complex PUBLIC ecpack_spectral_complex_headers ecpack::simple)

# --- The frozen copy of legacy ecCodes (tests/legacy_reference.cc), the reference of the tests, fuzzers
# and benchmarks: compiled with fixed floating-point options, independent of the ECPACK_SPECTRAL_COMPLEX_* options
# and after the user's flags, so that the tests detect when the library loses its protection ---

if(ECPACK_SPECTRAL_COMPLEX_BUILD_TESTS OR ECPACK_SPECTRAL_COMPLEX_BUILD_FUZZERS OR ECPACK_SPECTRAL_COMPLEX_BUILD_BENCHMARKS)
  set(ECPACK_SPECTRAL_COMPLEX_REFERENCE_FLAGS "")
  foreach(ecpack_spectral_complex_flag -fno-fast-math -ffp-contract=off)
    string(MAKE_C_IDENTIFIER "ECPACK_SPECTRAL_COMPLEX_REFERENCE_HAVE${ecpack_spectral_complex_flag}" ecpack_spectral_complex_var)
    ecpack_spectral_complex_check_flags(${ecpack_spectral_complex_var} COMPILE ${ecpack_spectral_complex_flag})
    if(${ecpack_spectral_complex_var})
      list(APPEND ECPACK_SPECTRAL_COMPLEX_REFERENCE_FLAGS ${ecpack_spectral_complex_flag})
    endif()
  endforeach()
  add_library(ecpack_spectral_complex_legacy_reference OBJECT tests/legacy_reference.cc)
  target_link_libraries(ecpack_spectral_complex_legacy_reference PUBLIC ecpack::simple_headers)
  target_include_directories(ecpack_spectral_complex_legacy_reference PUBLIC ${PROJECT_SOURCE_DIR}/tests)
  target_compile_options(ecpack_spectral_complex_legacy_reference PRIVATE ${ECPACK_SPECTRAL_COMPLEX_TEST_OPT_LEVEL} ${ECPACK_SPECTRAL_COMPLEX_REFERENCE_FLAGS})
  if(ECPACK_SPECTRAL_COMPLEX_BUILD_FUZZERS)
    target_compile_options(ecpack_spectral_complex_legacy_reference PRIVATE ${ECPACK_SPECTRAL_COMPLEX_FUZZER_COMPILE_OPTIONS})
  endif()
endif()

if(ECPACK_SPECTRAL_COMPLEX_BUILD_TESTS)
  if(ECPACK_SPECTRAL_COMPLEX_TOP_LEVEL)
    enable_testing()
  endif()
  add_subdirectory(tests)
endif()

# --- libFuzzer fuzzers (Clang only; see ECPACK_SPECTRAL_COMPLEX_FUZZER_* options above) ---

if(ECPACK_SPECTRAL_COMPLEX_BUILD_FUZZERS)
  add_subdirectory(tests/fuzz)
endif()

# --- Benchmarks (an overview of the speed; see benchmarks/) ---

if(ECPACK_SPECTRAL_COMPLEX_BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()

# --- Installation ---

if(ECPACK_SPECTRAL_COMPLEX_INSTALL)
  include(CMakePackageConfigHelpers)
  set(ECPACK_SPECTRAL_COMPLEX_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/ecpack_spectral_complex)

  install(DIRECTORY include/ecpack DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  install(TARGETS ecpack_spectral_complex_headers ecpack_spectral_complex EXPORT ecpack_spectral_complexTargets
          ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
  install(EXPORT ecpack_spectral_complexTargets NAMESPACE ecpack:: DESTINATION ${ECPACK_SPECTRAL_COMPLEX_CMAKE_DIR})

  configure_package_config_file(cmake/ecpack_spectral_complexConfig.cmake.in
    ${PROJECT_BINARY_DIR}/ecpack_spectral_complexConfig.cmake
    INSTALL_DESTINATION ${ECPACK_SPECTRAL_COMPLEX_CMAKE_DIR})
  write_basic_package_version_file(${PROJECT_BINARY_DIR}/ecpack_spectral_complexConfigVersion.cmake
    COMPATIBILITY SameMinorVersion)  # before 1.0.0 a new minor version may change the interface
  install(FILES
    ${PROJECT_BINARY_DIR}/ecpack_spectral_complexConfig.cmake
    ${PROJECT_BINARY_DIR}/ecpack_spectral_complexConfigVersion.cmake
    DESTINATION ${ECPACK_SPECTRAL_COMPLEX_CMAKE_DIR})
  install(FILES LICENSE CHANGELOG.md README.md docs/laplacian_operator.md DESTINATION ${CMAKE_INSTALL_DOCDIR})
endif()
