# SPDX-FileCopyrightText: 2026- European Centre for Medium-Range Weather Forecasts (ECMWF)
# SPDX-License-Identifier: Apache-2.0

# Included from src/eccodes/CMakeLists.txt (not added with add_subdirectory) so that the generated table is a source
# of the eccodes target in the same directory scope; source paths below are relative to src/eccodes.

# Param statistics mappings: the table of param variants is generated from the GRIB2 paramId definitions of this
# ecCodes source tree by a POSIX shell script (sh, awk, sort, cut), so that it always matches the definitions shipped
# with the library.
find_program( ECCODES_SH_EXECUTABLE NAMES sh )
if( NOT ECCODES_SH_EXECUTABLE )
    message( FATAL_ERROR "eccodes: cannot find 'sh', needed to generate the param statistics mappings" )
endif()

set( _eccodes_definitions ${PROJECT_SOURCE_DIR}/definitions )

# WMO and ECMWF local GRIB2 paramId definitions (e.g. total precipitation, 228, is ECMWF local).
set( _paramid_definitions
    ${_eccodes_definitions}/grib2/paramId.def
    ${_eccodes_definitions}/grib2/paramId.chemsplit.def
    ${_eccodes_definitions}/grib2/localConcepts/ecmf/paramId.def
    ${_eccodes_definitions}/grib2/localConcepts/ecmf/paramId.chemsplit.def
)
foreach( _file ${_paramid_definitions} )
    if( NOT EXISTS ${_file} )
        message( FATAL_ERROR "eccodes: cannot find definition file '${_file}', needed to generate the "
                             "param statistics mappings" )
    endif()
endforeach()

set( _statistics_generator ${CMAKE_CURRENT_LIST_DIR}/generate_statistics_mappings.sh )
set( _statistics_table_dir ${CMAKE_CURRENT_BINARY_DIR}/mappings/statistics )
set( _statistics_table     ${_statistics_table_dir}/StatisticsMappingsTable.inc )
add_custom_command(
    OUTPUT  ${_statistics_table}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${_statistics_table_dir}
    COMMAND ${ECCODES_SH_EXECUTABLE} ${_statistics_generator} ${_statistics_table} ${_paramid_definitions}
    DEPENDS ${_statistics_generator} ${_paramid_definitions}
    COMMENT "Generating param statistics mappings from ecCodes definitions"
    VERBATIM )

list( APPEND eccodes_src_files
    mappings/statistics/StatisticsMappings.cc
    mappings/statistics/StatisticsMappings.h
    mappings/statistics/StatisticsMappingsImpl.h
    ${_statistics_table}
)

# StatisticsMappingsImpl.h includes the generated table by its bare name.
set_source_files_properties( mappings/statistics/StatisticsMappings.cc PROPERTIES
    INCLUDE_DIRECTORIES ${_statistics_table_dir} )

# Public C++ API: #include "eccodes/mappings/statistics/StatisticsMappings.h"
install( FILES mappings/statistics/StatisticsMappings.h
         DESTINATION ${INSTALL_INCLUDE_DIR}/eccodes/mappings/statistics )
