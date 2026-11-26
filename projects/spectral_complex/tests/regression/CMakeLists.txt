# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Regression tests: bugs of legacy ecCodes and edge cases of the format

# ECC-2393: fields with a very steep spectrum (SPP random patterns) must encode; an operator that
# cannot be coded is an error, not an abort
sc_add_test(ecc_2393_steep_spectrum)
add_test(NAME ${SC_TEST_PREFIX}ecc_2393_steep_spectrum COMMAND sc_ecc_2393_steep_spectrum)

# GRIB-172: one packed row only (J - JS <= 1): no fit, the operator is 1
sc_add_test(grib_172_single_row)
add_test(NAME ${SC_TEST_PREFIX}grib_172_single_row COMMAND sc_grib_172_single_row)

# Zero-padded fields (ECC-2381) and fields whose packed part is zero or constant
sc_add_test(zero_packed_part)
add_test(NAME ${SC_TEST_PREFIX}zero_packed_part COMMAND sc_zero_packed_part)

# JS = J: everything unpacked (IEEE floats, also for GRIB1, as legacy ecCodes)
sc_add_test(full_sub_truncation)
add_test(NAME ${SC_TEST_PREFIX}full_sub_truncation COMMAND sc_full_sub_truncation)

# Underflow of the binary scale factor: legacy codes all packed coefficients as 0 (R = 0, E = 0)
sc_add_test(underflow_zero_codes)
add_test(NAME ${SC_TEST_PREFIX}underflow_zero_codes COMMAND sc_underflow_zero_codes)

# The imaginary part of m = 0 is decoded as 0; the GRIBEX sh bug stores a scaled row
sc_add_test(real_field_and_gribex_bug)
add_test(NAME ${SC_TEST_PREFIX}real_field_and_gribex_bug COMMAND sc_real_field_and_gribex_bug)

sc_label_tests(regression)
