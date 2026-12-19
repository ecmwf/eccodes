# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#
# ecCodes regression test suite (see README.md)
#
# Added with -DENABLE_INTERNAL_TESTS=ON (it needs BUILD_TOOLS, PRODUCT_GRIB and PRODUCT_BUFR).
# The tests are only registered with CTest when the label filter selects them, e.g.
#     ctest -L regsuite
# and they need the external test data in $ECCODES_REGSUITE_ROOT/{DATA,REF}.

# Python interpreter with the ecCodes Python bindings, used by the py_* tests.
# Can be overridden at test time with the environment variable ECCODES_REGSUITE_PYTHON.
if( NOT Python3_EXECUTABLE )
    find_package( Python3 COMPONENTS Interpreter QUIET )
endif()
set( ECCODES_REGSUITE_PYTHON "${Python3_EXECUTABLE}" )

foreach( _feature NETCDF JPEG PNG AEC FORTRAN MEMFS ECCODES_THREADS ECCODES_OMP_THREADS )
    if( HAVE_${_feature} )
        set( REGSUITE_HAVE_${_feature} 1 )
    else()
        set( REGSUITE_HAVE_${_feature} 0 )
    endif()
endforeach()

set( REGSUITE_LIB_DIR ${CMAKE_LIBRARY_OUTPUT_DIRECTORY} )
if( NOT REGSUITE_LIB_DIR )
    set( REGSUITE_LIB_DIR ${CMAKE_BINARY_DIR}/lib )
endif()
set( REGSUITE_TEST_DIR    ${CMAKE_CURRENT_BINARY_DIR}/tests )
set( REGSUITE_SCRATCH_DIR ${CMAKE_CURRENT_BINARY_DIR}/scratch )
set( REGSUITE_CACHE_DIR   ${CMAKE_CURRENT_BINARY_DIR}/cache )
set( REGSUITE_RUNNER      ${CMAKE_CURRENT_BINARY_DIR}/regsuite_run.sh )
set( REGSUITE_BIN_DIR     ${CMAKE_CURRENT_BINARY_DIR}/bin )

configure_file( include.in       ${REGSUITE_TEST_DIR}/include @ONLY )
configure_file( regsuite_run.sh.in ${REGSUITE_RUNNER} @ONLY
                FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE )

# The programs of the tests are built with the library and run by the test scripts
# (tests/apps/apps.inc, tests/apps_reference): tests/apps/<app>.cc and <app>.f90 give
# ${REGSUITE_BIN_DIR}/apps_<app> and apps_<app>_f90, tests/apps_reference/<name>.cc gives <name>
file( GLOB _regsuite_programs CONFIGURE_DEPENDS
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/apps/*.cc ${CMAKE_CURRENT_SOURCE_DIR}/tests/apps/*.f90
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/apps_reference/*.cc )
foreach( _source ${_regsuite_programs} )
    get_filename_component( _name ${_source} NAME_WE )
    if( NOT _source MATCHES "/apps_reference/" )
        set( _name apps_${_name} )
    endif()
    if( _source MATCHES "\\.f90$" )
        ecbuild_add_executable( TARGET          regsuite_${_name}_f90
                                OUTPUT_NAME     ${_name}_f90
                                SOURCES         ${_source}
                                CONDITION       HAVE_FORTRAN
                                LINKER_LANGUAGE Fortran
                                LIBS            eccodes_f90 eccodes
                                NOINSTALL )
        set( _target regsuite_${_name}_f90 )
        if( HAVE_FORTRAN AND CMAKE_Fortran_COMPILER_ID MATCHES "GNU" )
            target_compile_options( ${_target} PRIVATE -ffree-line-length-none )
        endif()
    else()
        ecbuild_add_executable( TARGET      regsuite_${_name}
                                OUTPUT_NAME ${_name}
                                SOURCES     ${_source}
                                DEFINITIONS ECCODES_APPS_HAVE_AEC=$<BOOL:${HAVE_AEC}>
                                            ECCODES_APPS_HAVE_JPEG=$<BOOL:${HAVE_JPEG}>
                                            ECCODES_APPS_HAVE_PNG=$<BOOL:${HAVE_PNG}>
                                LIBS        eccodes
                                NOINSTALL )
        set( _target regsuite_${_name} )
    endif()
    if( TARGET ${_target} )
        set_target_properties( ${_target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${REGSUITE_BIN_DIR} )
    endif()
endforeach()

# The tests source "./include" and use helper files (*.py, *.c, ...) from their working
# directory. Link the sources into the build tree so that nothing is written to the source tree.
file( GLOB _regsuite_files CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/tests
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/* )
foreach( _file ${_regsuite_files} )
    if( NOT EXISTS ${REGSUITE_TEST_DIR}/${_file} )
        file( CREATE_LINK ${CMAKE_CURRENT_SOURCE_DIR}/tests/${_file} ${REGSUITE_TEST_DIR}/${_file} SYMBOLIC )
    endif()
endforeach()

# Every tests/*.sh file is a test. A long test can be split into parts in a directory:
# every tests/<name>/*.sh file is a test, eccodes_regsuite_<name>_<part>.
# The test definitions are written to a file that is included by CTest at test time
# (see regsuite_ctest.cmake.in).
file( GLOB _regsuite_split_files CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/tests
      ${CMAKE_CURRENT_SOURCE_DIR}/tests/*/*.sh )
set( _defs "# Generated by regsuite/CMakeLists.txt. Do not edit.\n" )
set( _count 0 )
foreach( _file ${_regsuite_files} ${_regsuite_split_files} )
    if( NOT _file MATCHES "\\.sh$" OR IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/${_file} )
        continue()
    endif()
    string( REGEX REPLACE "\\.sh$" "" _name ${_file} )
    string( REPLACE "/" "_" _name ${_name} )
    set( _target eccodes_regsuite_${_name} )
    set( _labels "regsuite" )
    set( _extra "" )
    if( _name MATCHES "^PERFORMANCE-" )
        # Timings are only meaningful when nothing else runs
        set( _labels "performance" )
        set( _extra "RUN_SERIAL TRUE" )
    endif()
    string( APPEND _defs
        "add_test( ${_target} \"${REGSUITE_RUNNER}\" \"${_file}\" )\n"
        "set_tests_properties( ${_target} PROPERTIES LABELS \"${_labels}\" SKIP_RETURN_CODE 77 TIMEOUT 3600 "
        "WORKING_DIRECTORY \"${REGSUITE_TEST_DIR}\" ${_extra} )\n" )
    math( EXPR _count "${_count} + 1" )
endforeach()
file( WRITE ${CMAKE_CURRENT_BINARY_DIR}/regsuite_tests.cmake "${_defs}" )

configure_file( regsuite_ctest.cmake.in ${CMAKE_CURRENT_BINARY_DIR}/regsuite_ctest.cmake @ONLY )
set_property( DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES ${CMAKE_CURRENT_BINARY_DIR}/regsuite_ctest.cmake )

if( DEFINED ENV{ECCODES_REGSUITE_ROOT} )
    set( _root "$ENV{ECCODES_REGSUITE_ROOT}" )
else()
    set( _root "<unset>" )
endif()
ecbuild_info( "regsuite: ${_count} regression tests (run with 'ctest -L regsuite'), ECCODES_REGSUITE_ROOT=${_root}" )
