# SPDX-FileCopyrightText: 2026 European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Test names are prefixed to avoid collisions when built as part of ecCodes
set(SC_TEST_PREFIX "spectral_complex_")

# sc_add_test(<name> [SOURCES <sources...>])
# Builds <name>.cc into the executable sc_<name>, compiled like the library (optimised).
function(sc_add_test name)
  cmake_parse_arguments(ARG "" "" "SOURCES" ${ARGN})
  add_executable(sc_${name} ${CMAKE_CURRENT_SOURCE_DIR}/${name}.cc ${ARG_SOURCES})
  target_link_libraries(sc_${name} PRIVATE spectral_complex::spectral_complex spectral_complex_legacy_reference)
  target_include_directories(sc_${name} PRIVATE ${PROJECT_SOURCE_DIR}/tests)
  target_compile_options(sc_${name} PRIVATE ${SPECTRAL_COMPLEX_OPT_FLAGS})
  target_link_options(sc_${name} PRIVATE ${SPECTRAL_COMPLEX_FP_LINK_FLAGS})
  # The tests check with assert(): never compile them with NDEBUG (the Release flags contain -DNDEBUG)
  target_compile_options(sc_${name} PRIVATE -UNDEBUG)
endfunction()

# sc_label_tests(<label>)
# Labels all tests registered in the current directory with <label> and "spectral_complex"
# (select them with ctest -L <label>).
function(sc_label_tests label)
  get_property(tests DIRECTORY PROPERTY TESTS)
  if(tests)
    set_tests_properties(${tests} PROPERTIES LABELS "${label};spectral_complex")
  endif()
endfunction()

# Unit tests of the components; regression tests for bugs and edge cases of the format
add_subdirectory(unit)
add_subdirectory(regression)

# Install test: install into a temporary prefix, then find_package(spectral_complex <version>) from a user project
# (only for native builds that install: the user program runs on the build machine)
if(SPECTRAL_COMPLEX_INSTALL AND NOT CMAKE_CROSSCOMPILING)
  add_test(NAME ${SC_TEST_PREFIX}install
           COMMAND ${CMAKE_COMMAND}
                   -DBUILD_DIR=${PROJECT_BINARY_DIR}
                   -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/install_test
                   -DCONSUMER_DIR=${CMAKE_CURRENT_SOURCE_DIR}/install/consumer
                   -DGENERATOR=${CMAKE_GENERATOR}
                   -DCXX_COMPILER=${CMAKE_CXX_COMPILER}
                   -DVERSION=${PROJECT_VERSION}
                   -DCONFIG=$<CONFIG>
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/install/install_test.cmake)
  set_tests_properties(${SC_TEST_PREFIX}install PROPERTIES LABELS "install;spectral_complex" TIMEOUT 300)
endif()
