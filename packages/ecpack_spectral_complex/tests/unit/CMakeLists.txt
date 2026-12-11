# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Unit tests of the spectral complex packing components

# The laplacian operator against a frozen copy of legacy calculate_pfactor (tests/legacy_reference.h)
ecpack_spectral_complex_add_test(operator_reference)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}operator_reference COMMAND ecpack_spectral_complex_operator_reference)

# The IEEE and IBM floats of the unpacked coefficients against frozen copies of legacy ecCodes
ecpack_spectral_complex_add_test(optimal_operator)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}optimal_operator COMMAND ecpack_spectral_complex_optimal_operator)

ecpack_spectral_complex_add_test(optimal_operator_random)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}optimal_operator_random COMMAND ecpack_spectral_complex_optimal_operator_random)

ecpack_spectral_complex_add_test(float_values)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}float_values COMMAND ecpack_spectral_complex_float_values)

ecpack_spectral_complex_add_test(float_codes)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}float_codes COMMAND ecpack_spectral_complex_float_codes)

# Packing and unpacking against frozen copies of legacy pack_double and unpack_real
ecpack_spectral_complex_add_test(pack_reference)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}pack_reference COMMAND ecpack_spectral_complex_pack_reference)

ecpack_spectral_complex_add_test(api)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}api COMMAND ecpack_spectral_complex_api)

ecpack_spectral_complex_add_test(version)
target_compile_definitions(ecpack_spectral_complex_version PRIVATE "ECPACK_SPECTRAL_COMPLEX_PROJECT_VERSION=\"${PROJECT_VERSION}\"")
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}version COMMAND ecpack_spectral_complex_version)

ecpack_spectral_complex_label_tests(unit)
