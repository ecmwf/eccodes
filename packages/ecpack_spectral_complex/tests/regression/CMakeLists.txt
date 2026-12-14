# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Regression tests: bugs of legacy ecCodes and edge cases of the format

# ECC-2393: fields with a very steep spectrum (SPP random patterns) must encode; an operator that
# cannot be coded is an error, not an abort
ecpack_spectral_complex_add_test(ecc_2393_steep_spectrum)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}ecc_2393_steep_spectrum COMMAND ecpack_spectral_complex_ecc_2393_steep_spectrum)

# GRIB-172: one packed row only (J - JS <= 1): no fit, the operator is 1
ecpack_spectral_complex_add_test(optimal_operator_underflow)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}optimal_operator_underflow COMMAND ecpack_spectral_complex_optimal_operator_underflow)

ecpack_spectral_complex_add_test(parameters_out_of_range)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}parameters_out_of_range COMMAND ecpack_spectral_complex_parameters_out_of_range)

ecpack_spectral_complex_add_test(decodable_values)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}decodable_values COMMAND ecpack_spectral_complex_decodable_values)

ecpack_spectral_complex_add_test(decimal_scaling_order)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}decimal_scaling_order COMMAND ecpack_spectral_complex_decimal_scaling_order)

ecpack_spectral_complex_add_test(operator_limits)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}operator_limits COMMAND ecpack_spectral_complex_operator_limits)

ecpack_spectral_complex_add_test(optimal_operator_best_precision)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}optimal_operator_best_precision COMMAND ecpack_spectral_complex_optimal_operator_best_precision)

ecpack_spectral_complex_add_test(grib_172_single_row)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}grib_172_single_row COMMAND ecpack_spectral_complex_grib_172_single_row)

# ECC-2381: zero-padded fields with fewer than two packed rows above 1e-15: no fit, the operator is 1
ecpack_spectral_complex_add_test(ecc_2381_zero_padded)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}ecc_2381_zero_padded COMMAND ecpack_spectral_complex_ecc_2381_zero_padded)

# Zero-padded fields (ECC-2381) and fields whose packed part is zero or constant
ecpack_spectral_complex_add_test(zero_packed_part)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}zero_packed_part COMMAND ecpack_spectral_complex_zero_packed_part)

# JS = J: everything unpacked (IEEE floats, also for GRIB1, as legacy ecCodes)
ecpack_spectral_complex_add_test(full_sub_truncation)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}full_sub_truncation COMMAND ecpack_spectral_complex_full_sub_truncation)

# Underflow of the binary scale factor: legacy codes all packed coefficients as 0 (R = 0, E = 0)
ecpack_spectral_complex_add_test(underflow_zero_codes)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}underflow_zero_codes COMMAND ecpack_spectral_complex_underflow_zero_codes)

# The imaginary part of m = 0 is decoded as 0; the GRIBEX sh bug stores a scaled row
ecpack_spectral_complex_add_test(real_field_and_gribex_bug)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}real_field_and_gribex_bug COMMAND ecpack_spectral_complex_real_field_and_gribex_bug)

# Unpacking rounds every operation as IEEE arithmetic (nvc++ without -Kieee: vectorised pow and division)
ecpack_spectral_complex_add_test(unpack_ieee)
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}unpack_ieee COMMAND ecpack_spectral_complex_unpack_ieee)
# The same test compiled with the project flags only (ECPACK_SPECTRAL_COMPLEX_OPT_FLAGS), without the
# compile usage requirements of ecpack::spectral_complex and ecpack::simple: as ecCodes compiles its accessor
# (src/eccodes/accessor/DataComplexPackingNew.cc). The project flags alone must make the arithmetic IEEE.
add_executable(ecpack_spectral_complex_unpack_ieee_project_flags ${CMAKE_CURRENT_SOURCE_DIR}/unpack_ieee.cc)
# The library files, not the targets: no usage requirements
target_link_libraries(ecpack_spectral_complex_unpack_ieee_project_flags PRIVATE
  $<TARGET_FILE:ecpack_spectral_complex> $<TARGET_FILE:ecpack::simple>)
add_dependencies(ecpack_spectral_complex_unpack_ieee_project_flags ecpack_spectral_complex)
target_include_directories(ecpack_spectral_complex_unpack_ieee_project_flags PRIVATE
  $<TARGET_PROPERTY:ecpack_spectral_complex_headers,INTERFACE_INCLUDE_DIRECTORIES>
  $<TARGET_PROPERTY:ecpack::simple_headers,INTERFACE_INCLUDE_DIRECTORIES>
  ${PROJECT_SOURCE_DIR}/tests)
target_compile_features(ecpack_spectral_complex_unpack_ieee_project_flags PRIVATE cxx_std_17)
target_compile_options(ecpack_spectral_complex_unpack_ieee_project_flags PRIVATE ${ECPACK_SPECTRAL_COMPLEX_OPT_FLAGS} -UNDEBUG)
target_link_options(ecpack_spectral_complex_unpack_ieee_project_flags PRIVATE ${ECPACK_SPECTRAL_COMPLEX_FP_LINK_FLAGS})
add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}unpack_ieee_project_flags COMMAND ecpack_spectral_complex_unpack_ieee_project_flags)

# A consumer compiling the header code with -ffast-math after the usage requirements: NaN and infinity must
# still be rejected (a source file option comes after the target and interface options)
ecpack_spectral_complex_check_flags(ECPACK_SPECTRAL_COMPLEX_HAVE_FAST_MATH COMPILE -ffast-math)
if(ECPACK_SPECTRAL_COMPLEX_HAVE_FAST_MATH)
  ecpack_spectral_complex_add_test(fast_math_consumer)
  set(ecpack_spectral_complex_fast_math_options -ffast-math)
  # Clang warns about the infinity constants of the ecpack_simple headers with -ffast-math (intended here)
  ecpack_spectral_complex_check_flags(ECPACK_SPECTRAL_COMPLEX_HAVE_WNO_NAN_INFINITY_DISABLED COMPILE -Wno-nan-infinity-disabled)
  if(ECPACK_SPECTRAL_COMPLEX_HAVE_WNO_NAN_INFINITY_DISABLED)
    list(APPEND ecpack_spectral_complex_fast_math_options -Wno-nan-infinity-disabled)
  endif()
  set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/fast_math_consumer.cc PROPERTIES COMPILE_OPTIONS "${ecpack_spectral_complex_fast_math_options}")
  add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}fast_math_consumer COMMAND ecpack_spectral_complex_fast_math_consumer)
endif()

ecpack_spectral_complex_label_tests(regression)
