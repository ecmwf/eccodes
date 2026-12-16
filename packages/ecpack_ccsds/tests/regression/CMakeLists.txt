# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Regression tests: bugs found by robustness testing (malformed input, parameters, buffers,
# threads)

ecpack_ccsds_add_test(decode_zero_block_run)
ecpack_ccsds_add_test(decode_truncated)
ecpack_ccsds_add_test(decode_prefix)
ecpack_ccsds_add_test(parameter_validation)
ecpack_ccsds_add_test(encode_target_buffer)
ecpack_ccsds_add_test(encode_value_range)
ecpack_ccsds_add_test(encode_fp_contraction)
# The same test as a user of ecpack::ccsds builds it: without the project flags (but for the same
# CPU), so that only the usage requirements of the target apply
add_executable(encode_fp_contraction_consumer ${CMAKE_CURRENT_SOURCE_DIR}/encode_fp_contraction.cc)
target_link_libraries(encode_fp_contraction_consumer PRIVATE ecpack::ccsds)
target_compile_options(encode_fp_contraction_consumer PRIVATE ${ECPACK_CCSDS_TEST_OPT_LEVEL} ${ECPACK_CCSDS_ARCH_FLAGS})
ecpack_ccsds_test_fp_flags(encode_fp_contraction_consumer ${ECPACK_CCSDS_FP_SAFETY_FLAGS})
add_test(NAME ${ECPACK_CCSDS_TEST_PREFIX}encode_fp_contraction_consumer COMMAND encode_fp_contraction_consumer)
ecpack_ccsds_add_test(encode_large_samples)
ecpack_ccsds_add_test(max_encoded_size)
ecpack_ccsds_add_test(encode_byte_order)
ecpack_ccsds_add_test(split_selector_template)

# A user who compiles with -ffast-math must add -fno-fast-math after it (ECPACK_CCSDS_NO_FAST_MATH=ON; README,
# "Floating-point compiler options"): copies of these tests compiled so check that this suffices
ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_FAST_MATH COMPILE -ffast-math)
ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_NO_FAST_MATH COMPILE -fno-fast-math)  # not icc
# Clang 14 reports that -fno-fast-math after -ffast-math resets the contraction: as intended here
set(ecpack_ccsds_no_overriding_option "")
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_WNO_OVERRIDING_T_OPTION COMPILE -Wno-overriding-t-option)
  if(ECPACK_CCSDS_HAVE_WNO_OVERRIDING_T_OPTION)
    set(ecpack_ccsds_no_overriding_option -Wno-overriding-t-option)
  endif()
endif()
if(ECPACK_CCSDS_HAVE_FAST_MATH AND ECPACK_CCSDS_HAVE_NO_FAST_MATH)
  foreach(name parameter_validation encode_value_range)
    add_executable(${name}_fast_math ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cc)
    target_link_libraries(${name}_fast_math PRIVATE ecpack::ccsds)
    target_compile_options(${name}_fast_math PRIVATE -ffast-math -fno-fast-math ${ECPACK_CCSDS_OPT_FLAGS} ${ecpack_ccsds_no_overriding_option})
    ecpack_ccsds_test_fp_flags(${name}_fast_math -ffast-math -fno-fast-math ${ECPACK_CCSDS_FP_FLAGS})
    target_compile_definitions(${name}_fast_math PRIVATE NDEBUG)
    target_link_options(${name}_fast_math PRIVATE -ffast-math -fno-fast-math ${ecpack_ccsds_no_overriding_option})
    add_test(NAME ${ECPACK_CCSDS_TEST_PREFIX}${name}_fast_math COMMAND ${name}_fast_math)
  endforeach()
endif()
# A user who compiles and links with -ffast-math and only links ecpack::ccsds: the usage requirements
# add -fno-fast-math after the user's flags (the default ECPACK_CCSDS_NO_FAST_MATH=ON; AUTO only for the
# compilers that need it, OFF never)
if(ECPACK_CCSDS_HAVE_FAST_MATH AND "-fno-fast-math" IN_LIST ECPACK_CCSDS_FP_SAFETY_FLAGS)
  foreach(name parameter_validation encode_value_range)
    add_executable(${name}_user_fast_math ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cc)
    target_link_libraries(${name}_user_fast_math PRIVATE ecpack::ccsds)
    target_compile_options(${name}_user_fast_math PRIVATE -ffast-math -O2 ${ECPACK_CCSDS_ARCH_FLAGS} ${ecpack_ccsds_no_overriding_option})
    ecpack_ccsds_test_fp_flags(${name}_user_fast_math -ffast-math ${ECPACK_CCSDS_FP_SAFETY_FLAGS})
    target_compile_definitions(${name}_user_fast_math PRIVATE NDEBUG)
    target_link_options(${name}_user_fast_math PRIVATE -ffast-math ${ecpack_ccsds_no_overriding_option})
    add_test(NAME ${ECPACK_CCSDS_TEST_PREFIX}${name}_user_fast_math COMMAND ${name}_user_fast_math)
  endforeach()
endif()
ecpack_ccsds_add_test(encode_concurrent LIBS Threads::Threads)
ecpack_ccsds_add_test(decode_parallel LIBS Threads::Threads)
ecpack_ccsds_add_test(decode_thread_pool LIBS Threads::Threads)
ecpack_ccsds_add_test(encode_parallel LIBS Threads::Threads)
ecpack_ccsds_add_test(decode_float_precision LIBS Threads::Threads)

# Out of range access must be detected in debug builds: compiled with assertions
add_executable(span_bounds ${CMAKE_CURRENT_SOURCE_DIR}/span_bounds.cc)
target_link_libraries(span_bounds PRIVATE ecpack::ccsds)
target_compile_options(span_bounds PRIVATE -UNDEBUG)
add_test(NAME ${ECPACK_CCSDS_TEST_PREFIX}span_bounds COMMAND span_bounds)


# A user's code gets the floating-point options that this compiler needs (usage requirements):
# compiled without the project flags, for the same CPU
add_executable(consumer_flags ${CMAKE_CURRENT_SOURCE_DIR}/consumer_flags.cc)
target_link_libraries(consumer_flags PRIVATE ecpack::ccsds)
target_compile_options(consumer_flags PRIVATE ${ECPACK_CCSDS_TEST_OPT_LEVEL} ${ECPACK_CCSDS_ARCH_FLAGS})
ecpack_ccsds_test_fp_flags(consumer_flags ${ECPACK_CCSDS_FP_SAFETY_FLAGS})
add_test(NAME ${ECPACK_CCSDS_TEST_PREFIX}consumer_flags COMMAND consumer_flags)

# A user's program with several threads, linked only with ecpack::ccsds (no Threads::Threads of its own)
add_executable(consumer_threads ${CMAKE_CURRENT_SOURCE_DIR}/consumer_threads.cc)
target_link_libraries(consumer_threads PRIVATE ecpack::ccsds)
target_compile_options(consumer_threads PRIVATE ${ECPACK_CCSDS_TEST_OPT_LEVEL} ${ECPACK_CCSDS_ARCH_FLAGS})
add_test(NAME ${ECPACK_CCSDS_TEST_PREFIX}consumer_threads COMMAND consumer_threads)


# Translation units compiled for different instruction sets in one program (x86-64: -mavx2 and the
# baseline): each must use its own instances of the functions (One Definition Rule)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$" AND NOT CMAKE_CROSSCOMPILING)
  ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_MAVX2 COMPILE -mavx2)
  ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_MARCH_X86_64 COMPILE -march=x86-64)  # not icc, nvc++
  if(ECPACK_CCSDS_HAVE_MAVX2 AND ECPACK_CCSDS_HAVE_MARCH_X86_64)
    add_executable(isa_odr ${CMAKE_CURRENT_SOURCE_DIR}/isa_odr.cc ${CMAKE_CURRENT_SOURCE_DIR}/isa_odr_avx2.cc)
    target_link_libraries(isa_odr PRIVATE ecpack::ccsds)
    target_compile_options(isa_odr PRIVATE -O2 ${ECPACK_CCSDS_FP_FLAGS})
    set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/isa_odr.cc PROPERTIES COMPILE_OPTIONS "-march=x86-64")
    set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/isa_odr_avx2.cc PROPERTIES COMPILE_OPTIONS "-march=x86-64;-mavx2")
    add_test(NAME ${ECPACK_CCSDS_TEST_PREFIX}isa_odr COMMAND isa_odr)
  endif()
endif()

ecpack_ccsds_label_tests(regression)
