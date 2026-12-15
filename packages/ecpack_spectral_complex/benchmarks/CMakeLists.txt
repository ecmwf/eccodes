# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0
#
# ecpack_spectral_complex_bench: an overview of the speed of ecpack_spectral_complex (see ecpack_spectral_complex_bench.cc)
add_executable(ecpack_spectral_complex_bench ecpack_spectral_complex_bench.cc)
target_link_libraries(ecpack_spectral_complex_bench PRIVATE ecpack::spectral_complex ecpack_spectral_complex_legacy_reference)
target_include_directories(ecpack_spectral_complex_bench PRIVATE ${PROJECT_SOURCE_DIR}/tests)  # test_fields.h, legacy_reference.h
target_compile_options(ecpack_spectral_complex_bench PRIVATE ${ECPACK_SPECTRAL_COMPLEX_OPT_FLAGS})
target_compile_definitions(ecpack_spectral_complex_bench PRIVATE NDEBUG)
