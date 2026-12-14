# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Test names are prefixed to avoid collisions when built as part of ecCodes
set(ECPACK_CCSDS_TEST_PREFIX "ecpack_ccsds_")

# ecpack_ccsds_add_test(<name> [LIBS <libs...>])
# Builds <name>.cc into an executable and registers it as test ecpack_ccsds_<name>.
# Always compiled with ${ECPACK_CCSDS_OPT_FLAGS} (release mode).
# ecpack_ccsds_test_fp_flags(<target> <flags>...): tells the test (tests/fp_diagnostics.h) the
# floating-point options it is compiled with (CMAKE_CXX_FLAGS and the given options)
function(ecpack_ccsds_test_fp_flags target)
  # with the flags of the user (e.g. -fp-model=precise of icx, -ffast-math)
  string(JOIN " " flags ${CMAKE_CXX_FLAGS} ${ARGN})
  string(STRIP "${flags}" flags)
  string(REPLACE "\"" "\\\"" flags "${flags}")
  if(flags STREQUAL "")
    set(flags "(none)")
  endif()
  target_compile_definitions(${target} PRIVATE "ECPACK_CCSDS_TEST_FP_FLAGS=\"${flags}\"")
endfunction()

function(ecpack_ccsds_add_test name)
  cmake_parse_arguments(ARG "" "" "SOURCES;LIBS" ${ARGN})
  add_executable(${name} ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cc ${ARG_SOURCES})
  target_link_libraries(${name} PRIVATE ecpack::ccsds ${ARG_LIBS})
  target_compile_options(${name} PRIVATE ${ECPACK_CCSDS_OPT_FLAGS})
  ecpack_ccsds_test_fp_flags(${name} ${ECPACK_CCSDS_FP_FLAGS})
  target_link_options(${name} PRIVATE ${ECPACK_CCSDS_FP_LINK_FLAGS})
  target_compile_definitions(${name} PRIVATE NDEBUG)
  add_test(NAME ${ECPACK_CCSDS_TEST_PREFIX}${name} COMMAND ${name})
endfunction()

find_package(Threads REQUIRED)

# ecpack_ccsds_label_tests(<label>)
# Labels all tests registered in the current directory with <label> and "ecpack_ccsds"
# (select them with ctest -L <label>).
function(ecpack_ccsds_label_tests label)
  get_property(tests DIRECTORY PROPERTY TESTS)
  if(tests)
    set_tests_properties(${tests} PROPERTIES LABELS "${label};ecpack_ccsds")
  endif()
endfunction()

# Unit tests of the components; regression tests for bugs that were found
add_subdirectory(unit)
add_subdirectory(regression)
# The library compiles without warnings
add_subdirectory(warnings)

# Install test: install into a temporary prefix, then find_package(ecpack_ccsds <version>) from a user project
# (only for native builds that install: the user program runs on the build machine)
if(ECPACK_CCSDS_INSTALL AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME ${ECPACK_CCSDS_TEST_PREFIX}install
           COMMAND ${CMAKE_COMMAND}
                   -DBUILD_DIR=${PROJECT_BINARY_DIR}
                   -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/install_test
                   -DCONSUMER_DIR=${CMAKE_CURRENT_SOURCE_DIR}/install/consumer
                   -DGENERATOR=${CMAKE_GENERATOR}
                   -DCXX_COMPILER=${CMAKE_CXX_COMPILER}
                   -DVERSION=${PROJECT_VERSION}
                   -DCONFIG=$<CONFIG>
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/install/install_test.cmake)
  set_tests_properties(${ECPACK_CCSDS_TEST_PREFIX}install PROPERTIES LABELS "install;ecpack_ccsds" TIMEOUT 300)
endif()

# The compiler flag probes with a compiler that warns about another option on every call (the
# compiler is a shell script; the project is configured for the build machine)
if(UNIX AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME ${ECPACK_CCSDS_TEST_PREFIX}flag_probes
           COMMAND ${CMAKE_COMMAND} -S ${CMAKE_CURRENT_SOURCE_DIR}/flag_probes -B ${CMAKE_CURRENT_BINARY_DIR}/flag_probes
                   -G ${CMAKE_GENERATOR} -DCMAKE_CXX_COMPILER=${CMAKE_CURRENT_SOURCE_DIR}/flag_probes/compiler.sh)
  set_tests_properties(${ECPACK_CCSDS_TEST_PREFIX}flag_probes PROPERTIES
                       ENVIRONMENT "ECPACK_TEST_CXX=${CMAKE_CXX_COMPILER}" LABELS "regression;ecpack_ccsds" TIMEOUT 300)
endif()
