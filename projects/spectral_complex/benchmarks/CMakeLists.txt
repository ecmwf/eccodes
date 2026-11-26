# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0
#
# sc_bench: an overview of the speed of spectral_complex (see sc_bench.cc)
add_executable(sc_bench sc_bench.cc)
target_link_libraries(sc_bench PRIVATE spectral_complex::spectral_complex spectral_complex_legacy_reference)
target_include_directories(sc_bench PRIVATE ${PROJECT_SOURCE_DIR}/tests)  # test_fields.h, legacy_reference.h
target_compile_options(sc_bench PRIVATE ${SPECTRAL_COMPLEX_OPT_FLAGS})
target_compile_definitions(sc_bench PRIVATE NDEBUG)
