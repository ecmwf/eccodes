# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# libFuzzer fuzzers for simple packing (ECPACK_SIMPLE_BUILD_FUZZERS, Clang only).
# Built standalone: the library objects are instrumented with the same sanitizers as the
# fuzzers (see ECPACK_SIMPLE_FUZZER_* options in the top-level CMakeLists.txt), so this
# configuration cannot be combined with ECPACK_SIMPLE_BUILD_TESTS in one build directory.

# ecpack_simple_add_fuzzer(<name>)
function(ecpack_simple_add_fuzzer name)
  add_executable(${name} ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cc)
  target_link_libraries(${name} PRIVATE ecpack::simple)
  target_compile_options(${name} PRIVATE ${ECPACK_SIMPLE_FUZZER_COMPILE_OPTIONS} -Wall -Wextra)
  target_link_options(${name} PRIVATE ${ECPACK_SIMPLE_FUZZER_LINK_OPTIONS})
endfunction()

ecpack_simple_add_fuzzer(fuzz_simple_unpack)
