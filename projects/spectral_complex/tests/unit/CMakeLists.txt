# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Unit tests of the spectral complex packing components

# The laplacian operator against a frozen copy of legacy calculate_pfactor (tests/legacy_reference.h)
sc_add_test(operator_reference)
add_test(NAME ${SC_TEST_PREFIX}operator_reference COMMAND sc_operator_reference)

# The IEEE and IBM floats of the unpacked coefficients against frozen copies of legacy ecCodes
sc_add_test(optimal_operator)
add_test(NAME ${SC_TEST_PREFIX}optimal_operator COMMAND sc_optimal_operator)

sc_add_test(optimal_operator_random)
add_test(NAME ${SC_TEST_PREFIX}optimal_operator_random COMMAND sc_optimal_operator_random)

sc_add_test(float_values)
add_test(NAME ${SC_TEST_PREFIX}float_values COMMAND sc_float_values)

sc_add_test(float_codes)
add_test(NAME ${SC_TEST_PREFIX}float_codes COMMAND sc_float_codes)

# Packing and unpacking against frozen copies of legacy pack_double and unpack_real
sc_add_test(pack_reference)
add_test(NAME ${SC_TEST_PREFIX}pack_reference COMMAND sc_pack_reference)

sc_add_test(api)
add_test(NAME ${SC_TEST_PREFIX}api COMMAND sc_api)

sc_add_test(version)
target_compile_definitions(sc_version PRIVATE "SPECTRAL_COMPLEX_PROJECT_VERSION=\"${PROJECT_VERSION}\"")
add_test(NAME ${SC_TEST_PREFIX}version COMMAND sc_version)

sc_label_tests(unit)
