# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Regression tests: bugs found by robustness testing (invalid parameters and values, buffer
# sizes, hangs, undefined behaviour, data races)

ecpack_simple_add_test(reference_value_range)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}reference_value_range COMMAND ecpack_simple_reference_value_range)

ecpack_simple_add_test(no_output)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}no_output COMMAND ecpack_simple_no_output)

ecpack_simple_add_test(bits_per_value_range)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}bits_per_value_range COMMAND ecpack_simple_bits_per_value_range)

ecpack_simple_add_test(zero_values)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}zero_values COMMAND ecpack_simple_zero_values)

ecpack_simple_add_test(unpack_buffer_size)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}unpack_buffer_size COMMAND ecpack_simple_unpack_buffer_size)

ecpack_simple_add_test(field_range)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}field_range COMMAND ecpack_simple_field_range)

ecpack_simple_add_test(optimizer_parameters)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}optimizer_parameters COMMAND ecpack_simple_optimizer_parameters)

ecpack_simple_add_test(scale_factor_range)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}scale_factor_range COMMAND ecpack_simple_scale_factor_range)

ecpack_simple_add_test(pack_value_range)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}pack_value_range COMMAND ecpack_simple_pack_value_range)

ecpack_simple_add_test(no_optimizer)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}no_optimizer COMMAND ecpack_simple_no_optimizer)

ecpack_simple_add_test(optimizer_direct_range)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}optimizer_direct_range COMMAND ecpack_simple_optimizer_direct_range)

ecpack_simple_add_test(optimizer_scaling_overflow)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}optimizer_scaling_overflow COMMAND ecpack_simple_optimizer_scaling_overflow)

ecpack_simple_add_test(binary_scale_tiny_range)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}binary_scale_tiny_range COMMAND ecpack_simple_binary_scale_tiny_range)

ecpack_simple_add_test(values_range_limits)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}values_range_limits COMMAND ecpack_simple_values_range_limits)


# The optimiser used to convert an out-of-range double to long (undefined behaviour). The
# test needs an UBSan-instrumented copy of the library to observe it (float-cast-overflow
# is a separate sanitizer group for GCC); without sanitizers it only checks that packing
# the minimised input does not crash and stays consistent.
# Probes: optimised, instrumented code and the flags of the tests (some toolchains, e.g. zig,
# provide the sanitizer runtime only for unoptimised code or lack the non-recovering handlers)
set(CMAKE_REQUIRED_FLAGS "-O2 -fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=undefined,float-cast-overflow")
set(CMAKE_REQUIRED_LINK_OPTIONS "-fsanitize=undefined,float-cast-overflow")
check_cxx_source_compiles("int main(int argc, char** argv) { return *reinterpret_cast<const int*>(argv[0] + argc); }" ECPACK_SIMPLE_HAVE_UBSAN
                          FAIL_REGEX "not supported" "unrecognized" "[Uu]nknown")  # icc only warns
unset(CMAKE_REQUIRED_FLAGS)
unset(CMAKE_REQUIRED_LINK_OPTIONS)
if(ECPACK_SIMPLE_HAVE_UBSAN)
  add_library(ecpack_simple_ubsan STATIC EXCLUDE_FROM_ALL
    ${PROJECT_SOURCE_DIR}/src/Utils.cc
    ${PROJECT_SOURCE_DIR}/src/optimizer/BinDecOptimizer.cc)
  target_link_libraries(ecpack_simple_ubsan PUBLIC ecpack_simple_headers)
  target_compile_options(ecpack_simple_ubsan PRIVATE -fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=undefined,float-cast-overflow)
  add_executable(ecpack_simple_optimizer_overflow ${CMAKE_CURRENT_SOURCE_DIR}/optimizer_overflow.cc)
  target_link_libraries(ecpack_simple_optimizer_overflow PRIVATE ecpack_simple_ubsan)
  target_compile_options(ecpack_simple_optimizer_overflow PRIVATE -fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=undefined,float-cast-overflow)
  target_link_options(ecpack_simple_optimizer_overflow PRIVATE -fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=undefined,float-cast-overflow)
else()
  ecpack_simple_add_test(optimizer_overflow)
endif()
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}optimizer_overflow COMMAND ecpack_simple_optimizer_overflow)

# Misaligned memory accesses are detected by the alignment sanitizer
set(CMAKE_REQUIRED_FLAGS "-O2 -fsanitize=alignment -fno-sanitize-recover=alignment")
set(CMAKE_REQUIRED_LINK_OPTIONS "-fsanitize=alignment")
check_cxx_source_compiles("int main(int argc, char** argv) { return *reinterpret_cast<const int*>(argv[0] + argc); }" ECPACK_SIMPLE_HAVE_ALIGNMENT_SANITIZER
                          FAIL_REGEX "not supported" "unrecognized" "[Uu]nknown")
unset(CMAKE_REQUIRED_FLAGS)
unset(CMAKE_REQUIRED_LINK_OPTIONS)
if(ECPACK_SIMPLE_HAVE_ALIGNMENT_SANITIZER)
  ecpack_simple_add_test(unaligned_access)
  target_compile_options(ecpack_simple_unaligned_access PRIVATE -fsanitize=alignment -fno-sanitize-recover=alignment)
  target_link_options(ecpack_simple_unaligned_access PRIVATE -fsanitize=alignment -fno-sanitize-recover=alignment)
  add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}unaligned_access COMMAND ecpack_simple_unaligned_access)
endif()

ecpack_simple_add_test(u128_shift)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}u128_shift COMMAND ecpack_simple_u128_shift)

# Calls from several threads at once. A data race is reported by a build of the whole project with
# the thread sanitizer (-fsanitize=thread, e.g. the tsan preset of ecCodes)
ecpack_simple_add_test(table_init_race)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}table_init_race COMMAND ecpack_simple_table_init_race)

ecpack_simple_add_test(unpack_float_precision)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}unpack_float_precision COMMAND ecpack_simple_unpack_float_precision)

ecpack_simple_add_test(pack_fp_contraction)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}pack_fp_contraction COMMAND ecpack_simple_pack_fp_contraction)
# The same test as a user of ecpack::simple builds it: without the project flags
# (but for the same CPU), so that only the usage requirements apply
add_executable(ecpack_simple_pack_fp_contraction_consumer ${CMAKE_CURRENT_SOURCE_DIR}/pack_fp_contraction.cc)
target_link_libraries(ecpack_simple_pack_fp_contraction_consumer PRIVATE ecpack::simple)
target_compile_options(ecpack_simple_pack_fp_contraction_consumer PRIVATE ${ECPACK_SIMPLE_TEST_OPT_LEVEL} ${ECPACK_SIMPLE_ARCH_FLAGS})
ecpack_simple_test_fp_flags(ecpack_simple_pack_fp_contraction_consumer ${ECPACK_SIMPLE_FP_SAFETY_FLAGS})
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}pack_fp_contraction_consumer COMMAND ecpack_simple_pack_fp_contraction_consumer)

ecpack_simple_add_test(binary_scale_large_range)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}binary_scale_large_range COMMAND ecpack_simple_binary_scale_large_range)

ecpack_simple_add_test(bit_packing_reference)
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}bit_packing_reference COMMAND ecpack_simple_bit_packing_reference)

# A user who compiles with -ffast-math must add -fno-fast-math after it (ECPACK_SIMPLE_NO_FAST_MATH=ON;
# README, "Floating-point compiler options"): copies of these tests that compile the library
# sources so check that this suffices for the validation of the values and parameters. Not the tests of denormal values: linking with
# -ffast-math makes the CPU flush them to zero, which a library cannot prevent.
ecpack_simple_check_flags(ECPACK_SIMPLE_HAVE_FAST_MATH COMPILE -ffast-math)
ecpack_simple_check_flags(ECPACK_SIMPLE_HAVE_NO_FAST_MATH COMPILE -fno-fast-math)  # not icc
# Clang 14 reports that -fno-fast-math after -ffast-math resets the contraction: as intended here
set(ecpack_simple_no_overriding_option "")
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  ecpack_simple_check_flags(ECPACK_SIMPLE_HAVE_WNO_OVERRIDING_T_OPTION COMPILE -Wno-overriding-t-option)
  if(ECPACK_SIMPLE_HAVE_WNO_OVERRIDING_T_OPTION)
    set(ecpack_simple_no_overriding_option -Wno-overriding-t-option)
  endif()
endif()
if(ECPACK_SIMPLE_HAVE_FAST_MATH AND ECPACK_SIMPLE_HAVE_NO_FAST_MATH)
  foreach(name field_range optimizer_direct_range reference_value_range optimizer_scaling_overflow pack_value_range)
    add_executable(ecpack_simple_${name}_fast_math ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cc
                   ${PROJECT_SOURCE_DIR}/src/Utils.cc ${PROJECT_SOURCE_DIR}/src/optimizer/BinDecOptimizer.cc)
    target_link_libraries(ecpack_simple_${name}_fast_math PRIVATE ecpack::simple_headers Threads::Threads)  # time limit (tests/time_limit.h)
    target_compile_options(ecpack_simple_${name}_fast_math PRIVATE -ffast-math -fno-fast-math ${ECPACK_SIMPLE_OPT_FLAGS} ${ecpack_simple_no_overriding_option})
    ecpack_simple_test_fp_flags(ecpack_simple_${name}_fast_math -ffast-math -fno-fast-math ${ECPACK_SIMPLE_FP_FLAGS})
    target_compile_definitions(ecpack_simple_${name}_fast_math PRIVATE NDEBUG)
    target_link_options(ecpack_simple_${name}_fast_math PRIVATE -ffast-math -fno-fast-math ${ecpack_simple_no_overriding_option})
    add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}${name}_fast_math COMMAND ecpack_simple_${name}_fast_math)
    set_tests_properties(${ECPACK_SIMPLE_TEST_PREFIX}${name}_fast_math PROPERTIES TIMEOUT 120)
  endforeach()
endif()

# A user who compiles and links with -ffast-math and only links ecpack::simple: the
# usage requirements add -fno-fast-math after the user's flags (the default
# ECPACK_SIMPLE_NO_FAST_MATH=ON; AUTO only for the compilers that need it, OFF never). The header
# functions check the values.
if(ECPACK_SIMPLE_HAVE_FAST_MATH AND "-fno-fast-math" IN_LIST ECPACK_SIMPLE_FP_SAFETY_FLAGS)
  foreach(name api errors utils_ranges)
    add_executable(ecpack_simple_${name}_user_fast_math ${PROJECT_SOURCE_DIR}/tests/unit/${name}.cc)
    target_link_libraries(ecpack_simple_${name}_user_fast_math PRIVATE ecpack::simple Threads::Threads)  # errors.cc: threads
    target_compile_options(ecpack_simple_${name}_user_fast_math PRIVATE -ffast-math -O2 ${ECPACK_SIMPLE_ARCH_FLAGS} ${ecpack_simple_no_overriding_option})
    ecpack_simple_test_fp_flags(ecpack_simple_${name}_user_fast_math -ffast-math ${ECPACK_SIMPLE_FP_SAFETY_FLAGS})
    target_compile_definitions(ecpack_simple_${name}_user_fast_math PRIVATE NDEBUG)
    target_link_options(ecpack_simple_${name}_user_fast_math PRIVATE -ffast-math ${ecpack_simple_no_overriding_option})
    add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}${name}_user_fast_math COMMAND ecpack_simple_${name}_user_fast_math)
    set_tests_properties(${ECPACK_SIMPLE_TEST_PREFIX}${name}_user_fast_math PROPERTIES TIMEOUT 120)
  endforeach()
endif()

# A user's code gets the floating-point options that this compiler needs (usage requirements):
# compiled without the project flags, for the same CPU
add_executable(ecpack_simple_consumer_flags ${CMAKE_CURRENT_SOURCE_DIR}/consumer_flags.cc)
target_link_libraries(ecpack_simple_consumer_flags PRIVATE ecpack::simple)
target_compile_options(ecpack_simple_consumer_flags PRIVATE ${ECPACK_SIMPLE_TEST_OPT_LEVEL} ${ECPACK_SIMPLE_ARCH_FLAGS})
ecpack_simple_test_fp_flags(ecpack_simple_consumer_flags ${ECPACK_SIMPLE_FP_SAFETY_FLAGS})
add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}consumer_flags COMMAND ecpack_simple_consumer_flags)
set_tests_properties(${ECPACK_SIMPLE_TEST_PREFIX}consumer_flags PROPERTIES TIMEOUT 10)  # a hang is a failure

ecpack_simple_label_tests(regression)
