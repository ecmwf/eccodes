# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# libFuzzer fuzzers for ecpack_ccsds (ECPACK_CCSDS_BUILD_FUZZERS, Clang only).
# Each fuzzer is linked with the same sanitizer instrumentation as the library code
# (see ECPACK_CCSDS_FUZZER_* options in the top-level CMakeLists.txt).

# ecpack_ccsds_add_fuzzer(<name> [LIBS <libs...>])
function(ecpack_ccsds_add_fuzzer name)
  cmake_parse_arguments(ARG "" "" "LIBS" ${ARGN})
  add_executable(${name} ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cc)
  target_link_libraries(${name} PRIVATE ecpack::ccsds ${ARG_LIBS})
  target_compile_options(${name} PRIVATE ${ECPACK_CCSDS_FUZZER_COMPILE_OPTIONS} -Wall -Wextra)
  target_link_options(${name} PRIVATE ${ECPACK_CCSDS_FUZZER_LINK_OPTIONS})
endfunction()

find_package(Threads REQUIRED)

# Sequential vs parallel ecpack_ccsds decoder agreement
ecpack_ccsds_add_fuzzer(fuzz_ecpack_ccsds_decode LIBS Threads::Threads)

# Seed corpus generator (a normal executable, not instrumented)
add_executable(ecpack_ccsds_fuzz_seeds ${CMAKE_CURRENT_SOURCE_DIR}/generate_seeds.cc)
target_link_libraries(ecpack_ccsds_fuzz_seeds PRIVATE ecpack::ccsds)
