# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Test names are prefixed to avoid collisions when built as part of ecCodes
set(ECPACK_SIMPLE_TEST_PREFIX "ecpack_simple_")

# ecpack_simple_add_test(<name> [SOURCES <sources...>])
# Builds <name>.cc into the executable ecpack_simple_<name>, compiled like the library (optimised).
# ecpack_simple_test_fp_flags(<target> <flags>...): tells the test (tests/fp_diagnostics.h) the floating-point
# options it is compiled with (CMAKE_CXX_FLAGS and the given options)
function(ecpack_simple_test_fp_flags target)
  # with the flags of the user (e.g. -fp-model=precise of icx, -ffast-math)
  string(JOIN " " flags ${CMAKE_CXX_FLAGS} ${ARGN})
  string(STRIP "${flags}" flags)
  string(REPLACE "\"" "\\\"" flags "${flags}")
  if(flags STREQUAL "")
    set(flags "(none)")
  endif()
  target_compile_definitions(${target} PRIVATE "ECPACK_SIMPLE_TEST_FP_FLAGS=\"${flags}\"")
endfunction()

function(ecpack_simple_add_test name)
  cmake_parse_arguments(ARG "" "" "SOURCES" ${ARGN})
  add_executable(ecpack_simple_${name} ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cc ${ARG_SOURCES})
  # Threads: tests with threads and the time limit (time_limit.h); glibc before 2.34 needs -pthread
  target_link_libraries(ecpack_simple_${name} PRIVATE ecpack::simple Threads::Threads)
  target_compile_options(ecpack_simple_${name} PRIVATE ${ECPACK_SIMPLE_OPT_FLAGS})
  ecpack_simple_test_fp_flags(ecpack_simple_${name} ${ECPACK_SIMPLE_FP_FLAGS})
  target_link_options(ecpack_simple_${name} PRIVATE ${ECPACK_SIMPLE_FP_LINK_FLAGS})
  target_compile_definitions(ecpack_simple_${name} PRIVATE NDEBUG)
endfunction()

# ecpack_simple_label_tests(<label>)
# Labels all tests registered in the current directory with <label> and "ecpack_simple"
# (select them with ctest -L <label>).
function(ecpack_simple_label_tests label)
  get_property(tests DIRECTORY PROPERTY TESTS)
  if(tests)
    set_tests_properties(${tests} PROPERTIES LABELS "${label};ecpack_simple")
  endif()
endfunction()

include(CheckCXXSourceCompiles)
find_package(Threads REQUIRED)

# Unit tests of the components; regression tests for bugs that were found
add_subdirectory(unit)
add_subdirectory(regression)
# The library compiles without warnings
add_subdirectory(warnings)

# Install test: install into a temporary prefix, then find_package(ecpack_simple <version>) from a user project
# (only for native builds that install: the user program runs on the build machine)
if(ECPACK_SIMPLE_INSTALL AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}install
           COMMAND ${CMAKE_COMMAND}
                   -DBUILD_DIR=${PROJECT_BINARY_DIR}
                   -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/install_test
                   -DCONSUMER_DIR=${CMAKE_CURRENT_SOURCE_DIR}/install/consumer
                   -DGENERATOR=${CMAKE_GENERATOR}
                   -DCXX_COMPILER=${CMAKE_CXX_COMPILER}
                   -DVERSION=${PROJECT_VERSION}
                   -DCONFIG=$<CONFIG>
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/install/install_test.cmake)
  set_tests_properties(${ECPACK_SIMPLE_TEST_PREFIX}install PROPERTIES LABELS "install;ecpack_simple" TIMEOUT 300)
endif()

# The compiler flag probes with a compiler that warns about another option on every call (the
# compiler is a shell script; the project is configured for the build machine)
if(UNIX AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME ${ECPACK_SIMPLE_TEST_PREFIX}flag_probes
           COMMAND ${CMAKE_COMMAND} -S ${CMAKE_CURRENT_SOURCE_DIR}/flag_probes -B ${CMAKE_CURRENT_BINARY_DIR}/flag_probes
                   -G ${CMAKE_GENERATOR} -DCMAKE_CXX_COMPILER=${CMAKE_CURRENT_SOURCE_DIR}/flag_probes/compiler.sh)
  set_tests_properties(${ECPACK_SIMPLE_TEST_PREFIX}flag_probes PROPERTIES
                       ENVIRONMENT "ECPACK_TEST_CXX=${CMAKE_CXX_COMPILER}" LABELS "regression;ecpack_simple" TIMEOUT 300)
endif()
