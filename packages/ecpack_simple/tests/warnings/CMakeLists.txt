# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# The library compiles without warnings: the sources and a user program of the public headers
# (warnings.cc), compiled with the warnings of this compiler as errors. The test builds the target
# ecpack_simple_warnings, which is not part of the build (so that a warning of a new compiler does not break
# it).
if(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang|IntelLLVM)$")
  set(ecpack_simple_warning_flags -Wall -Wextra -Wpedantic -Werror)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Intel")
  set(ecpack_simple_warning_flags -Wall -Wextra -Werror -diag-disable=10441)  # 10441: icpc is deprecated
elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(NVHPC|PGI)$")
  set(ecpack_simple_warning_flags -Werror)
elseif(MSVC)
  # Without conversions (4244), as for the other compilers, and
  # unreachable code (4702): false positives after inlining
  set(ecpack_simple_warning_flags /W4 /WX /wd4244 /wd4702)
else()
  return()
endif()

add_library(ecpack_simple_warnings OBJECT EXCLUDE_FROM_ALL
  ${CMAKE_CURRENT_SOURCE_DIR}/warnings.cc
  ${PROJECT_SOURCE_DIR}/src/Utils.cc
  ${PROJECT_SOURCE_DIR}/src/optimizer/BinDecOptimizer.cc)
target_link_libraries(ecpack_simple_warnings PRIVATE ecpack::simple_headers)
target_compile_options(ecpack_simple_warnings PRIVATE ${ECPACK_SIMPLE_OPT_FLAGS} ${ecpack_simple_warning_flags})
target_compile_definitions(ecpack_simple_warnings PRIVATE NDEBUG)

add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}warnings
         COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ecpack_simple_warnings --config $<CONFIG>)
# One build at a time in the build tree
set_tests_properties(${ECPACK_SIMPLE_TEST_PREFIX}warnings PROPERTIES LABELS "regression;ecpack_simple" RESOURCE_LOCK build_tree TIMEOUT 600)
