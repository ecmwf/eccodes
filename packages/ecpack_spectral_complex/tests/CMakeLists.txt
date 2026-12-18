# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Test names are prefixed to avoid collisions when built as part of ecCodes
set(ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX "ecpack_spectral_complex_")

# ecpack_spectral_complex_add_test(<name> [SOURCES <sources...>])
# Builds <name>.cc into the executable ecpack_spectral_complex_<name>, compiled like the library (optimised).
function(ecpack_spectral_complex_add_test name)
  cmake_parse_arguments(ARG "" "" "SOURCES" ${ARGN})
  add_executable(ecpack_spectral_complex_${name} ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cc ${ARG_SOURCES})
  target_link_libraries(ecpack_spectral_complex_${name} PRIVATE ecpack::spectral_complex ecpack_spectral_complex_legacy_reference)
  target_include_directories(ecpack_spectral_complex_${name} PRIVATE ${PROJECT_SOURCE_DIR}/tests)
  target_compile_options(ecpack_spectral_complex_${name} PRIVATE ${ECPACK_SPECTRAL_COMPLEX_OPT_FLAGS})
  target_link_options(ecpack_spectral_complex_${name} PRIVATE ${ECPACK_SPECTRAL_COMPLEX_FP_LINK_FLAGS})
  # The tests check with assert(): never compile them with NDEBUG (the Release flags contain -DNDEBUG)
  target_compile_options(ecpack_spectral_complex_${name} PRIVATE -UNDEBUG)
endfunction()

# ecpack_spectral_complex_label_tests(<label>)
# Labels all tests registered in the current directory with <label> and "ecpack_spectral_complex"
# (select them with ctest -L <label>).
function(ecpack_spectral_complex_label_tests label)
  get_property(tests DIRECTORY PROPERTY TESTS)
  if(tests)
    set_tests_properties(${tests} PROPERTIES LABELS "${label};ecpack_spectral_complex")
  endif()
endfunction()

# Unit tests of the components; regression tests for bugs and edge cases of the format
add_subdirectory(unit)
add_subdirectory(regression)

# Install test: install into a temporary prefix, then find_package(ecpack_spectral_complex <version>) from a user project
# (only for native builds that install: the user program runs on the build machine)
if(ECPACK_SPECTRAL_COMPLEX_INSTALL AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}install
           COMMAND ${CMAKE_COMMAND}
                   -DBUILD_DIR=${PROJECT_BINARY_DIR}
                   -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/install_test
                   -DCONSUMER_DIR=${CMAKE_CURRENT_SOURCE_DIR}/install/consumer
                   -DGENERATOR=${CMAKE_GENERATOR}
                   -DCXX_COMPILER=${CMAKE_CXX_COMPILER}
                   -DVERSION=${PROJECT_VERSION}
                   -DCONFIG=$<CONFIG>
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/install/install_test.cmake)
  set_tests_properties(${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}install PROPERTIES LABELS "install;ecpack_spectral_complex" TIMEOUT 300)
endif()

# The compiler flag probes with a compiler that warns about another option on every call (the
# compiler is a shell script; the project is configured for the build machine)
if(UNIX AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME ${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}flag_probes
           COMMAND ${CMAKE_COMMAND} -S ${CMAKE_CURRENT_SOURCE_DIR}/flag_probes -B ${CMAKE_CURRENT_BINARY_DIR}/flag_probes
                   -G ${CMAKE_GENERATOR} -DCMAKE_CXX_COMPILER=${CMAKE_CURRENT_SOURCE_DIR}/flag_probes/compiler.sh)
  set_tests_properties(${ECPACK_SPECTRAL_COMPLEX_TEST_PREFIX}flag_probes PROPERTIES
                       ENVIRONMENT "ECPACK_TEST_CXX=${CMAKE_CXX_COMPILER}" LABELS "regression;ecpack_spectral_complex" TIMEOUT 300)
endif()
