# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# libFuzzer fuzzers for spectral complex packing (SPECTRAL_COMPLEX_BUILD_FUZZERS, Clang only).
# Built standalone: the library objects are instrumented with the same sanitizers as the
# fuzzers (see SPECTRAL_COMPLEX_FUZZER_* options in the top-level CMakeLists.txt), so this
# configuration cannot be combined with SPECTRAL_COMPLEX_BUILD_TESTS in one build directory.

# sc_add_fuzzer(<name>)
function(sc_add_fuzzer name)
  add_executable(${name} ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cc)
  target_link_libraries(${name} PRIVATE spectral_complex::spectral_complex spectral_complex_legacy_reference)
  target_include_directories(${name} PRIVATE ${PROJECT_SOURCE_DIR}/tests)  # legacy_reference.h
  target_compile_options(${name} PRIVATE ${SPECTRAL_COMPLEX_FUZZER_COMPILE_OPTIONS} -Wall -Wextra)
  target_link_options(${name} PRIVATE ${SPECTRAL_COMPLEX_FUZZER_LINK_OPTIONS})
endfunction()

sc_add_fuzzer(fuzz_spectral_unpack)
sc_add_fuzzer(fuzz_spectral_pack)
