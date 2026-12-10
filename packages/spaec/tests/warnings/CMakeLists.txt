# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# The library compiles without warnings: a user program of the public headers (warnings.cc),
# compiled with the warnings of this compiler as errors, for the baseline instruction set and (x86-64)
# with AVX2. The test builds the target spaec_warnings, which is not part of the build (so that a
# warning of a new compiler does not break it).
if(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang|IntelLLVM)$")
  set(spaec_warning_flags -Wall -Wextra -Wpedantic -Werror)
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Intel")
  set(spaec_warning_flags -Wall -Wextra -Werror -diag-disable=10441)  # 10441: icpc is deprecated
elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(NVHPC|PGI)$")
  set(spaec_warning_flags -Werror)
elseif(MSVC)
  set(spaec_warning_flags /W4 /WX)
else()
  return()
endif()

add_library(spaec_warnings OBJECT EXCLUDE_FROM_ALL ${CMAKE_CURRENT_SOURCE_DIR}/warnings.cc)
target_link_libraries(spaec_warnings PRIVATE spaec::spaec)
target_compile_options(spaec_warnings PRIVATE ${SPAEC_OPT_FLAGS} ${spaec_warning_flags})
target_compile_definitions(spaec_warnings PRIVATE NDEBUG)

include(CheckCXXCompilerFlag)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
  check_cxx_compiler_flag(-mavx2 SPAEC_HAVE_MAVX2)
  if(SPAEC_HAVE_MAVX2)
    add_library(spaec_warnings_avx2 OBJECT EXCLUDE_FROM_ALL ${CMAKE_CURRENT_SOURCE_DIR}/warnings.cc)
    target_link_libraries(spaec_warnings_avx2 PRIVATE spaec::spaec)
    target_compile_options(spaec_warnings_avx2 PRIVATE ${SPAEC_OPT_FLAGS} -mavx2 ${spaec_warning_flags})
    target_compile_definitions(spaec_warnings_avx2 PRIVATE NDEBUG)
    add_dependencies(spaec_warnings spaec_warnings_avx2)
  endif()
endif()

add_test(NAME ${SPAEC_TEST_PREFIX}warnings
         COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target spaec_warnings --config $<CONFIG>)
# One build at a time in the build tree
set_tests_properties(${SPAEC_TEST_PREFIX}warnings PROPERTIES LABELS "regression;spaec" RESOURCE_LOCK build_tree TIMEOUT 600)
