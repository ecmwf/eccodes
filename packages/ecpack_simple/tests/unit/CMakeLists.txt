# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Unit tests of the simple packing components

ecpack_simple_add_test(check_array_codec)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}check_array_codec_16 COMMAND ecpack_simple_check_array_codec double 10000 16)

# bit_packing.cc includes the generated reference data bit_packing_data.cc (gen_bitpacking_data.py)
ecpack_simple_add_test(bit_packing)
foreach(bpv RANGE 3 64)
  add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}bit_packing_${bpv} COMMAND ecpack_simple_bit_packing ${bpv})
endforeach()


ecpack_simple_add_test(u128)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}u128 COMMAND ecpack_simple_u128)

ecpack_simple_add_test(u128_add_sub)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}u128_add_sub COMMAND ecpack_simple_u128_add_sub)

ecpack_simple_add_test(power)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}power COMMAND ecpack_simple_power)

ecpack_simple_add_test(bit_packing_element)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}bit_packing_element COMMAND ecpack_simple_bit_packing_element 10)

ecpack_simple_add_test(codec_binary)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}codec_binary COMMAND ecpack_simple_codec_binary)

ecpack_simple_add_test(float_encoding)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}float_encoding COMMAND ecpack_simple_float_encoding)

ecpack_simple_add_test(utils_ranges)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}utils_ranges COMMAND ecpack_simple_utils_ranges)

ecpack_simple_add_test(binary_exhaustive)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}binary_exhaustive COMMAND ecpack_simple_binary_exhaustive)

ecpack_simple_add_test(optimizers)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}optimizers COMMAND ecpack_simple_optimizers)

ecpack_simple_add_test(float_formats)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}float_formats COMMAND ecpack_simple_float_formats)

# Every result of src/Utils.cc against a frozen copy of the earlier implementation
ecpack_simple_add_test(utils_reference)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}utils_reference COMMAND ecpack_simple_utils_reference)

ecpack_simple_add_test(errors)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}errors COMMAND ecpack_simple_errors)

ecpack_simple_add_test(api)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}api COMMAND ecpack_simple_api)

ecpack_simple_add_test(version)
target_compile_definitions(ecpack_simple_version PRIVATE "ECPACK_SIMPLE_PROJECT_VERSION=\"${PROJECT_VERSION}\"")
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}version COMMAND ecpack_simple_version)

ecpack_simple_add_test(fp_environment)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}fp_environment COMMAND ecpack_simple_fp_environment)

ecpack_simple_add_test(u128_reference)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}u128_reference COMMAND ecpack_simple_u128_reference)

ecpack_simple_label_tests(unit)

# The unit tests check with assert(): compile them without NDEBUG (the test functions add it, and
# the Release flags contain -DNDEBUG), so that the assertions of the tests and of the header code
# they instantiate are active
get_property(unit_test_targets DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
foreach(target IN LISTS unit_test_targets)
  get_target_property(definitions ${target} COMPILE_DEFINITIONS)
  if(definitions)
    list(REMOVE_ITEM definitions NDEBUG)
    set_target_properties(${target} PROPERTIES COMPILE_DEFINITIONS "${definitions}")
  endif()
  target_compile_options(${target} PRIVATE -UNDEBUG)
endforeach()
