# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# The library compiles without warnings: a user program of the public headers (warnings.cc),
# compiled with the warnings of this compiler as errors, for the baseline instruction set and (x86-64)
# with AVX2. The test builds the target ecpack_ccsds_warnings, which is not part of the build (so that a
# warning of a new compiler does not break it).
if(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang|IntelLLVM)$")
  set(ecpack_ccsds_warning_flags -Wall -Wextra -Wpedantic -Werror)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Intel")
  set(ecpack_ccsds_warning_flags -Wall -Wextra -Werror -diag-disable=10441)  # 10441: icpc is deprecated
elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(NVHPC|PGI)$")
  set(ecpack_ccsds_warning_flags -Werror)
elseif(MSVC)
  # Without conversions (4244, 4245, 4267) and shadowing (4458), as for the other compilers, and
  # unreachable code (4702): false positives after inlining
  set(ecpack_ccsds_warning_flags /W4 /WX /wd4244 /wd4245 /wd4267 /wd4458 /wd4702)
else()
  return()
endif()

add_library(ecpack_ccsds_warnings OBJECT EXCLUDE_FROM_ALL ${CMAKE_CURRENT_SOURCE_DIR}/warnings.cc)
target_link_libraries(ecpack_ccsds_warnings PRIVATE ecpack::ccsds)
target_compile_options(ecpack_ccsds_warnings PRIVATE ${ECPACK_CCSDS_OPT_FLAGS} ${ecpack_ccsds_warning_flags})
target_compile_definitions(ecpack_ccsds_warnings PRIVATE NDEBUG)

if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
  ecpack_ccsds_check_flags(ECPACK_CCSDS_HAVE_MAVX2 COMPILE -mavx2)
  if(ECPACK_CCSDS_HAVE_MAVX2)
    add_library(ecpack_ccsds_warnings_avx2 OBJECT EXCLUDE_FROM_ALL ${CMAKE_CURRENT_SOURCE_DIR}/warnings.cc)
    target_link_libraries(ecpack_ccsds_warnings_avx2 PRIVATE ecpack::ccsds)
    target_compile_options(ecpack_ccsds_warnings_avx2 PRIVATE ${ECPACK_CCSDS_OPT_FLAGS} -mavx2 ${ecpack_ccsds_warning_flags})
    target_compile_definitions(ecpack_ccsds_warnings_avx2 PRIVATE NDEBUG)
    add_dependencies(ecpack_ccsds_warnings ecpack_ccsds_warnings_avx2)
  endif()
endif()

add_test(NAME ${ECPACK_CCSDS_TEST_PREFIX}warnings
         COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ecpack_ccsds_warnings --config $<CONFIG>)
# One build at a time in the build tree
set_tests_properties(${ECPACK_CCSDS_TEST_PREFIX}warnings PROPERTIES LABELS "regression;ecpack_ccsds" RESOURCE_LOCK build_tree TIMEOUT 600)
