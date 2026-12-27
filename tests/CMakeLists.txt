# tests/CMakeLists.txt
#
# Configure the file which all CMake tests will include
configure_file( include.ctest.sh.in  include.ctest.sh @ONLY )

execute_process( COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/utils.sh   ${CMAKE_CURRENT_BINARY_DIR} )

# Build the executables used by test scripts
################################################
list(APPEND test_c_bins
    codes_oss_scanner_api
    list_codetable_flagtable_keys
    wmo_read_bufr_from_file
    wmo_read_gts_from_file
    wmo_read_any_from_file
    wmo_read_any_from_file_with_offset
    wmo_read_any_from_stream
    grib_bpv_limit
    grib_double_cmp
    grib_element_index_range
    grib_jpeg_element_index
    grib_element_index_codedvalues
    grib_set_float_array
    grib_subnormal_range
    grib_number_too_large
    grib_precision_too_large
    grib_precision_no_values
    grib_pack_extreme_values
    grib_ccsds_truncated
    grib_simple_element
    grib_repack_failure
    grib_simple_packing_multi_field
    grib_bitmap_truncated
    read_any
    julian
    grib_update_sections_lengths
    grib_indexing
    grib_fieldset
    grib_multi_from_message
    grib_clone_headers_only
    grib_read_index
    grib_set_large_message_fail
    unit_tests
    bufr_keys_iter
    bufr_keys_iter_header
    codes_get_string_small_buffer
    grib_keys_iter
    grib_keys_iter_skip
    grib_geo_iter
    grib_nearest_test
    grib_util_set_spec
    grib_util_set_spec2
    grib_util_set_spec_reduced_missing
    grib_check_param_concepts
    grib_local_MeteoFrance
    grib_2nd_order_numValues
    grib_optimize_scaling
    grib_optimize_scaling_sh
    grib_set_force
    grib_run_length_packing
    grib_partial_message
    grib_codedValues_as_bytes
    grib_get_header_length
    grib_ecc-1467
    grib_array_elements
    grib_ecc-1431
    grib_ecc-1433
    grib_ecc-1764
    grib_ecc-2005
    grib_ecc-2019
    grib_ecc-2034
    grib_ecc-2045
    grib_ecc-2188
    grib_ecc-2191
    grib_ecc-2393
    grib_spectral_complex_optimal
    grib_spectral_complex_element
    bufr_ecc-517
    bufr_ecc-1288
    bufr_ecc-2011
    bufr_edition0
    bufr_get_element
    bufr_extract_headers
    bufr_check_descriptors
    bufr_coordinate_descriptors
    codes_new_from_samples
    codes_dump_action_tree
    codes_set_samples_path
    codes_compare_keys
    codes_dump_content
    codes_codetable
    codes_get_string
    grib_sh_ieee64
    grib_set_bytes
    grib_copy_message
    grib_packing_order
    grib_unpack_subarray
    grib_sh_imag
    grib_spectral
    grib_lam_bf
    grib_shape_of_the_earth
    grib_lam_gp)

if( eccodes_HAVE_ECKIT_GEO AND eccodes_HAVE_GEOGRAPHY )
    foreach( tool
        grib_eckit_geo_projection
        grib_eckit_geo_proj_string
        grib_geo_iterator)
        list(APPEND test_c_bins ${tool})
    endforeach()
endif()

foreach( tool ${test_c_bins} )
    # here we use the fact that each tool has only one C file that matches its name
    ecbuild_add_executable( TARGET    ${tool}
                            NOINSTALL
                            SOURCES   ${tool}.cc
                            LIBS      eccodes )
endforeach()
# codes_oss_scanner_api uses std::thread: with glibc < 2.34 pthread_create is in libpthread
target_link_libraries( codes_oss_scanner_api Threads::Threads )
if( HAVE_ECCODES_THREADS OR HAVE_ECCODES_OMP_THREADS )
    # codes_oss_scanner_api dump_threads needs a thread-safe library
    target_compile_definitions( codes_oss_scanner_api PRIVATE ECCODES_OSS_SCANNER_THREADS )
endif()

# Benchmark of CCSDS and simple packing through the API (not a test: benchmarks/packing_api.py runs it)
ecbuild_add_executable( TARGET    packing_api
                        NOINSTALL
                        SOURCES   benchmarks/packing_api.cc
                        LIBS      eccodes )


# Now add each test (shell scripts)
#################################################
if( HAVE_BUILD_TOOLS )

    # These tests do not require any data downloads
    # and are generally quick
    list(APPEND tests_basic
        grib_double_array_as_long
        codes_info
        codes_deprecated
        codes_get_string_small_buffer
        unit_tests
        julian
        grib_dump_samples
        bufr_dump_samples
        bufr_check_descriptors
        definitions
        grib2_version
        grib2_wmo_tables
        grib_accessors
        grib_calendar
        grib_md5
        grib_cfNames
        grib_packing_order
        filter_substr
        filter_contains
        filter_size
        filter_is_one_of
        filter_is_in_list
        filter_transient_darray
        grib_ecpoint
        grib_s2s
        grib_crra
        grib_uerra
        grib_fire
        grib_generalised_tiles
        # grib_true_imagery
        grib2_wave_spectra
        grib2_probability
        grib_suppressed
        grib_destine_mars_keys
        grib_destine_test_mars_keys
        grib_2nd_order_numValues
        grib_ecc-136
        grib_ecc-530
        grib_ecc-922
        grib_ecc-966
        grib_ecc-967
        grib_ecc-1150
        grib_ecc-1053
        grib_ecc-1065
        grib_ecc-1167
        grib_ecc-1170
        grib_ecc-1195
        grib_ecc-1212
        grib_ecc-1230
        grib_ecc-1258
        grib_ecc-1260
        grib_ecc-1261
        grib_ecc-1271
        grib_ecc-1315
        grib_ecc-1322
        grib_ecc-1319
        grib_ecc-1406
        grib_ecc-1440
        grib_ecc-1560
        grib_ecc-1571
        grib_ecc-1654
        grib_ecc-1671
        grib_ecc-1708
        grib_ecc-1734
        grib_ecc-1766
        grib_ecc-1829
        grib_ecc-2140
        grib_ecc-2317
        grib_ecc-2319
        grib_ecc-2332
        grib_ecc-2339
        bufr_ecc-1028
        bufr_ecc-912
        bufr_ecc-1195
        bufr_ecc-1259
        bufr_ecc-1290
        bufr_ecc-1304
        bufr_ecc-1347
        bufr_ecc-1395
        bufr_ecc-1840
        bufr_json_samples
        bufr_ecc-359
        bufr_ecc-517
        bufr_ecc-2011
        bufr_ecc-2153
        bufr_ecc-2300
        bufr_local_tables_subcentre
        bufr_delayed_replication
        bufr_nested_replications
        grib_efas
        grib_sh_imag
        grib_spectral
        grib_levtype
        grib2_product_templates
        grib_grid_unstructured
        grib_grid_lambert_conformal
        grib_grid_polar_stereographic
        grib_ij_direction_increment
        grib_g1day_of_the_year_date
        grib_paramid_chemid_split
        grib_cmp_paramtype
        grib_cmp_timeSpan
        grib_stattype
        grib_ecc-2000
        grib_ecc-2221
        grib_ecc-2218
        grib_ecc-2240
        grib_ecc-2242
        grib_ecc-2248
        grib_ecc-2254
        grib_ecc-2264
        grib_ecc-2265
        grib_ecc-2338
        grib_ecc-2352
        grib_ecc-2342
        grib_shape_of_the_earth
        grib_ecc-2359
        grib_ecc-2374
        grib_ecc-2382
        grib_ecc-2380
        grib_sh_zero_padded
        grib_subnormal_range
        grib_number_too_large
        grib_precision_too_large
        grib_precision_no_values
    )

    # These tests require data downloads
    # and/or take much longer
    list(APPEND tests_extra
        error_codes
        grib_typeOfLevel
        grib_mtg2_switch
        grib_timeSpanConcept
        grib_datasetForLocal
        grib_isGridded_isSpectral
        grib_data_quality_checks
        grib_check_message_validity
        grib_update_sections_lengths
        grib_units_bias_factor
        grib_set_large_message_fail
        grib_g1monthlydate
        grib_get_header_length
        grib_g1fcperiod
        grib_bpv_limit
        grib_complex
        grib_double_cmp
        grib_element_index_range
        grib_pack_extreme_values
        grib_ccsds_empty_data
        grib_ccsds_truncated
        grib_simple_element
        grib_repack_failure
        grib_simple_packing_multi_field
        grib_reference_value_not_finite
        grib_bitmap_truncated
        grib2_section_length_corrupt
        grib2_section_number_invalid
        grib_paramtypeConcept
        grib_element
        grib_change_packing
        grib_complex_spatial_differencing
        grib_codedValues_as_bytes
        grib_run_length_packing
        grib_grid_space_view
        grib_partial_message
        grib_partial_geometry
        grib_true_imagery
        grib_headers_only
        grib_unpack_subarray
        grib_count
        grib_clone_headers_only
        filter_dump_content
        wmo_read_bufr_from_file
        wmo_read_gts_from_file
        wmo_read_any_from_file
        wmo_read_any_from_file_with_offset
        wmo_read_any_from_stream
        bufr_edition0
        bufr_templates
        bufr_rdbSubTypes
        bufr_dump_data
        bufr_dump_descriptors
        bufr_coordinate_descriptors
        bufr_dump_subset
        bufr_dump_decode_filter
        bufr_dump_encode_filter
        bufrdc_desc_ref
        bufrdc_ref
        bufr_compare
        bufr_copy
        bufr_count
        bufr_get
        bufr_operators
        bufr_filter_misc
        bufr_filter_datetime
        bufr_filter_fail
        bufr_filter_extract_subsets
        bufr_filter_extract_datetime
        bufr_filter_extract_area
        bufr_filter_unpack_pack
        bufr_filter_skipExtraKeyAttributes
        bufr_indexing
        bufr_json_data
        bufr_ls
        bufr_ls_json
        bufr_change_edition
        bufr_keys_iter
        bufr_keys_iter_header
        grib_keys_iter
        grib_keys_iter_skip
        grib_geo_iter
        grib_to_json
        grib_to_ppm
        grib_list_keys
        grib_histogram
        bufr_get_element
        bufr_wmo_tables
        bufr_extract_headers
        extract_offsets
        bufr_operator_203
        bufr_ecc-147
        bufr_ecc-389
        bufr_ecc-673
        bufr_ecc-428
        bufr_ecc-286
        bufr_ecc-288
        bufr_ecc-313
        bufr_ecc-616
        bufr_ecc-686
        bufr_ecc-690
        bufr_ecc-379
        bufr_ecc-393
        bufr_ecc-433
        bufr_ecc-750
        bufr_ecc-765
        bufr_ecc-875
        bufr_ecc-887
        bufr_ecc-1187
        bufr_ecc-1305
        bufr_ecc-1476
        bufr_ecc-1623
        bufr_ecc-1785
        bufr_ecc-1958
        bufr_ecc-1938
        bufr_ecc-2030
        bufr_ecc-2037
        bufr_ecc-2100
        bufr_ecc-2189
        grib_488
        grib_ecc-490
        grib_ecc-756
        grib_ecc-806
        grib_ecc-873
        grib_ecc-600
        grib_ecc-813
        grib_ecc-923
        grib_ecc-979
        grib_ecc-984
        grib_ecc-1000
        grib_ecc-1001
        grib_ecc-1030
        grib_ecc-1364
        grib_ecc-1397
        grib_ecc-1425
        grib_ecc-1467
        grib_array_elements
        grib_ecc-1764
        grib_ecc-1792
        grib_ecc-1806
        #grib_ecc-1898
        grib_ecc-1907
        grib_ecc-1941
        grib_ecc-1942
        grib_ecc-1992
        grib_ecc-2005
        grib_ecc-2006
        grib_ecc-2013
        grib_ecc-2019
        grib_ecc-2034
        grib_ecc-2045
        grib_ecc-2050
        grib_ecc-2052
        grib_ecc-2137
        grib_ecc-2188
        grib_ecc-2191
        grib_ecc-2230
        grib_ecc-2268
        grib_ecc-2366
        grib_ecc-2393
        grib_modelName
        grib_sub_hourly
        grib_set_bytes
        grib_set_force
        bufr_ecc-556
        codes_assert
        codes_ecc-1698
        codes_ecc-1929
        codes_ecc-2192
        codes_get_string
        codes_codetable
        gts_get
        gts_ls
        gts_count
        gts_compare
        gts_dump
        wrap
        hdf5
        taf
        pseudo_diag
        bufr_set
        grib_ieee
        grib1_gds_not_present
        grib_sh_ieee64
        grib_optimize_scaling
        grib_optimize_scaling_sh
        grib_lam_bf
        grib_laplacian_operator
        grib_lam_gp
        grib1to2
        grib2to1
        grib1to3
        grib2to3
        grib2_templates
        grib2_chemicals_aerosols
        grib3_templates
        grib_bad
        codes_oss_scanner
        grib_ls
        grib_ls_json
        grib_filter
        grib_filter_fail
        grib_multi
        grib_nearest_test
        pseudo_budg
        grib_gridType
        grib_gridSpec
        grib_eckit_geo_projections
        grib_fieldset
        grib_octahedral
        grib_grid_mercator
        grib_global
        grib_concept
        grib_copy_message
        grib_decimalPrecision
        grib_bitsPerValue
        grib_get_fail
        grib_missing
        grib_local_ECMWF
        grib_step
        grib_set
        grib_set_fail
        grib_iterator
        grib_iterator_fail
        grib_proj_string
        grib_compare
        grib_copy
        grib_level
        grib_indexing
        grib_bitmap
        grib_bitmap_coded_values
        grib_secondary_bitmap
        grib_list
        grib_second_order
        grib_second_order_repack_exact
        grib_multi_from_message
        grib_change_scanning
        grib_statistics
        read_any
        codes_new_from_samples
        codes_dump_action_tree
        codes_set_samples_path
        codes_compare_keys
        codes_dump_content
        codes_to_double
        grib_dump
        grib_dump_debug
        grib_dump_json
        grib_local_MeteoFrance
        grib_local_NCEP
        grib_neg_fctime
        codes_split_file
        grib_lc-gcr
        grib_mars_keys1
        grib_mars_keys2)

    if( eccodes_HAVE_ECKIT_GEO AND eccodes_HAVE_GEOGRAPHY )
        list(APPEND tests_extra grib_geo_iterator)
        list(APPEND tests_extra grib_filter_gridSpec)
    endif()

    if( HAVE_AEC AND ENABLE_EXTRA_TESTS )
        list(APPEND tests_extra grib_ecc-1431)
        list(APPEND tests_extra grib_ecc-1433)
    endif()

    if( ECCODES_INSTALL_EXTRA_TOOLS AND ENABLE_EXTRA_TESTS )
        list(APPEND tests_extra metar_ls metar_filter metar_get metar_dump metar_compare)
    endif()

    if( HAVE_FORTRAN AND ENABLE_EXTRA_TESTS )
        list(APPEND tests_extra bufr_dump_encode_fortran)
        list(APPEND tests_extra bufr_dump_decode_fortran)
    endif()

    if( ENABLE_EXTRA_TESTS )
        list(APPEND tests_extra grib_util_set_spec)
        list(APPEND tests_extra grib_util_set_spec2)
        list(APPEND tests_extra grib_util_set_spec_reduced_missing)
        list(APPEND tests_extra grib_padding)
        list(APPEND tests_extra grib_tigge_conversions1)
        list(APPEND tests_extra grib_tigge_conversions2)
        list(APPEND tests_extra bufr_dump_encode_C)
        list(APPEND tests_extra bufr_dump_decode_C)
        list(APPEND tests_extra bufr_dump_encode_python)
        list(APPEND tests_extra bufr_dump_decode_python)
        list(APPEND tests_extra list_codetable_flagtable_keys)
    endif()

    # These tests do not require any data downloads
    foreach( test ${tests_basic} )
        ecbuild_add_test( TARGET  eccodes_t_${test}
                          TYPE    SCRIPT
                          LABELS  "sanity"
                          COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/${test}.sh )
    endforeach()
    # The Nside-overflow case of ANT-2026-9BA3OVEM: with eckit::geo in use its
    # isMessageValid check builds a HEALPix grid of 12*Nside*Nside points, which wraps to
    # the declared number of data points (1745690304) and allocates ~90 GiB, so the
    # process is killed by the scheduler's memory limit (EC_MEMKILL on the HPC legs).
    # Disable the test when eckit is built with eckit::geo, until eckit rejects sizes
    # that overflow; the ecCodes native iterator performs an overflow-safe check.
    ecbuild_add_test( TARGET  eccodes_t_grib_grid_healpix
                      TYPE    SCRIPT
                      CONDITION NOT eccodes_HAVE_ECKIT_GEO
                      LABELS  "sanity"
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_grid_healpix.sh )
    ecbuild_add_test( TARGET eccodes_t_grib_check_gaussian_grids
                      TYPE SCRIPT
                      CONDITION ECCODES_INSTALL_EXTRA_TOOLS AND ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_check_gaussian_grids.sh
                      TEST_DEPENDS eccodes_download_gribs )
    ecbuild_add_test( TARGET eccodes_t_grib_repair
                      TYPE SCRIPT
                      CONDITION ECCODES_INSTALL_EXTRA_TOOLS AND ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_repair.sh
                      TEST_DEPENDS eccodes_download_gribs )


    # Note: making the test dependent on the grib files (with DEPENDS)
    #       means they will be downloaded at "make" time
    #       rather than when you do "ctest". Use TEST_DEPENDS instead
    foreach( test ${tests_extra} )
        ecbuild_add_test( TARGET eccodes_t_${test}
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/${test}.sh
                      RESOURCES asca_139.t1.ref
                      TEST_DEPENDS eccodes_download_gribs eccodes_download_tigge_gribs
                                   eccodes_download_bufrs eccodes_download_bufr_refs
                                   eccodes_download_metars eccodes_download_gts
                                   eccodes_download_lcgcr_gribs eccodes_download_gridspec_gribs )
    endforeach()

    if( ENABLE_EXTRA_TESTS )
        set_tests_properties( eccodes_t_bufr_dump_encode_C PROPERTIES TIMEOUT 2500 )

        if( HAVE_FORTRAN )
            set_tests_properties( eccodes_t_bufr_dump_encode_fortran PROPERTIES TIMEOUT 2500 )
        endif()
    endif()


    ###########################################
    # Note: the reference file is in the tests dir not data dir!
    ecbuild_add_test( TARGET eccodes_t_grib_grid_lamb_az_eq_area
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_grid_lamb_az_eq_area.sh
                      RESOURCES grib_lamb_az_eq_area.ref
                      TEST_DEPENDS eccodes_download_gribs )

    # These ones are conditional
    ###########################################
    ecbuild_add_test( TARGET eccodes_t_tools_data_from_stdin
                      TYPE SCRIPT
                      CONDITION NOT ECCODES_ON_WINDOWS AND ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tools_data_from_stdin.sh
                      TEST_DEPENDS eccodes_download_bufrs )

    ecbuild_add_test( TARGET eccodes_t_bufr_ecc-197
                      TYPE SCRIPT
                      CONDITION NOT ECCODES_ON_WINDOWS AND ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/bufr_ecc-197.sh
                      TEST_DEPENDS eccodes_download_bufrs )
    ecbuild_add_test( TARGET eccodes_t_bufr_ecc-1288
                      TYPE SCRIPT
                      CONDITION NOT ECCODES_ON_WINDOWS AND ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/bufr_ecc-1288.sh
                      TEST_DEPENDS eccodes_download_bufrs eccodes_download_bufr_refs )


    if( ENABLE_EXTRA_TESTS AND (HAVE_ECCODES_THREADS OR HAVE_ECCODES_OMP_THREADS) )
        # These carry their own #pragma omp, so they need the flag on their own
        # compile line; linking eccodes PRIVATE does not propagate it.
        set( eccodes_thread_test_libs eccodes ${CMAKE_THREAD_LIBS_INIT} )
        if( HAVE_ECCODES_OMP_THREADS )
            list( APPEND eccodes_thread_test_libs OpenMP::OpenMP_CXX )
        endif()

        ecbuild_add_executable( TARGET    grib_encode_threads
                                NOINSTALL
                                SOURCES   grib_encode_threads.cc
                                LIBS      ${eccodes_thread_test_libs} )
        ecbuild_add_test( TARGET eccodes_t_grib_encode_threads
                          TYPE SCRIPT
                          COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_encode_threads.sh )

        ecbuild_add_executable( TARGET    grib_threads_gh-643-index
                                NOINSTALL
                                SOURCES   grib_threads_gh-643-index.cc
                                LIBS      ${eccodes_thread_test_libs} )
        ecbuild_add_test( TARGET eccodes_t_grib_threads_gh-643-index
                          TYPE SCRIPT
                          COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_threads_gh-643-index.sh )

        foreach( test grib_encode_threads2 grib_threads_ecc-604-encode bufr_encode_threads grib_multi_from_message_threads )
            ecbuild_add_executable( TARGET    ${test}
                                    NOINSTALL
                                    SOURCES   ${test}.cc
                                    LIBS      ${eccodes_thread_test_libs} )
        endforeach()
        ecbuild_add_test( TARGET eccodes_t_grib_encode_threads2
                          TYPE SCRIPT
                          TEST_DEPENDS eccodes_download_gribs
                          COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_encode_threads2.sh )
        ecbuild_add_test( TARGET eccodes_t_bufr_encode_threads
                          TYPE SCRIPT
                          TEST_DEPENDS eccodes_download_bufrs
                          COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/bufr_encode_threads.sh )

        ecbuild_add_executable( TARGET    grib_threads_ecc-899-index
                                NOINSTALL
                                SOURCES   grib_threads_ecc-899-index.cc
                                LIBS      ${eccodes_thread_test_libs} )
        ecbuild_add_test( TARGET eccodes_t_grib_threads_ecc-899-index
                          TYPE SCRIPT
                          COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_threads_ecc-899-index.sh )

        ecbuild_add_test( TARGET eccodes_t_grib_multi_from_message_threads
                          TYPE SCRIPT
                          TEST_DEPENDS eccodes_download_gribs
                          COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_multi_from_message_threads.sh )

        # Decoding BUFR messages in an OpenMP parallel loop. OpenMP threads are POSIX threads,
        # so this also works when ecCodes is built with ENABLE_ECCODES_THREADS
        find_package( OpenMP COMPONENTS CXX )
        if( OpenMP_CXX_FOUND )
            ecbuild_add_executable( TARGET    bufr_decode_threads
                                    NOINSTALL
                                    SOURCES   bufr_decode_threads.cc
                                    LIBS      ${eccodes_thread_test_libs} OpenMP::OpenMP_CXX )
            ecbuild_add_test( TARGET eccodes_t_bufr_decode_threads
                              TYPE SCRIPT
                              TEST_DEPENDS eccodes_download_bufrs
                              COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/bufr_decode_threads.sh )
        endif()
    endif()

    if( NOT ECCODES_ON_WINDOWS )
        ecbuild_add_executable( TARGET    extract_offsets
                                NOINSTALL
                                SOURCES   extract_offsets.cc
                                LIBS      eccodes )
        ecbuild_add_executable( TARGET    grib_partial_geometry
                                NOINSTALL
                                SOURCES   grib_partial_geometry.cc
                                LIBS      eccodes )
    endif()

    ecbuild_add_test( TARGET eccodes_t_grib_to_netcdf
                      TYPE SCRIPT
                      CONDITION HAVE_NETCDF AND ENABLE_EXTRA_TESTS AND NOT ECCODES_ON_WINDOWS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_to_netcdf.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_jpeg
                      TYPE SCRIPT
                      CONDITION HAVE_JPEG AND ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_jpeg.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_element_index_codedvalues
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_element_index_codedvalues.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_set_float_array
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_set_float_array.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_jpeg_element_index
                      TYPE SCRIPT
                      CONDITION HAVE_JPEG AND ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_jpeg_element_index.sh )

    ecbuild_add_test( TARGET eccodes_t_grib_png
                      TYPE SCRIPT
                      CONDITION HAVE_PNG AND ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_png.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_ccsds
                      TYPE SCRIPT
                      CONDITION HAVE_AEC AND ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_ccsds.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_simple_packing_legacy
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_simple_packing_legacy.sh
                      TEST_DEPENDS eccodes_download_gribs )

    # These three tests expect the legacy packing code to round like IEEE arithmetic. It is compiled with
    # the user's flags only, so they are enabled only if CMAKE_CXX_FLAGS has the options for it:
    # -fno-fast-math -ffp-contract=off (GCC, Clang, icx/icpx), -fp-model=precise -no-fma (icc) or
    # -Kieee -Mnofma (nvc++)
    set( ECCODES_TESTS_IEEE_FLAGS OFF )
    if( CMAKE_CXX_FLAGS MATCHES "-fno-fast-math|-fp-model=precise|-Kieee" AND
        CMAKE_CXX_FLAGS MATCHES "-ffp-contract=off|-no-fma|-Mnofma" )
        set( ECCODES_TESTS_IEEE_FLAGS ON )
    endif()
    ecbuild_add_test( TARGET eccodes_t_grib_spectral_complex_legacy
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS AND ECCODES_TESTS_IEEE_FLAGS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_spectral_complex_legacy.sh
                      TEST_DEPENDS eccodes_download_gribs )
    ecbuild_add_test( TARGET eccodes_t_grib_decimal_scale_factor_exact
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS AND ECCODES_TESTS_IEEE_FLAGS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_decimal_scale_factor_exact.sh )

    ecbuild_add_test( TARGET eccodes_t_grib_spectral_complex_optimal
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS AND ECCODES_TESTS_IEEE_FLAGS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_spectral_complex_optimal.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_spectral_complex_element
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_spectral_complex_element.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_simple_packing_data_size
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_simple_packing_data_size.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_ccsds_flags
                      TYPE SCRIPT
                      CONDITION HAVE_AEC AND ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_ccsds_flags.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_ccsds_not_enforce
                      TYPE SCRIPT
                      CONDITION HAVE_AEC AND ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_ccsds_not_enforce.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_ccsds_restricted
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_ccsds_restricted.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_ccsds_selector
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_ccsds_selector.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_ccsds_preprocess
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_ccsds_preprocess.sh
                      TEST_DEPENDS eccodes_download_gribs )

    ecbuild_add_test( TARGET eccodes_t_grib_ccsds_error_codes
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_ccsds_error_codes.sh )

    ecbuild_add_test( TARGET eccodes_t_grib_check_param_concepts
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_check_param_concepts.sh )

    ecbuild_add_test( TARGET eccodes_t_grib_check_concept_keys
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_check_concept_keys.sh )

    ecbuild_add_test( TARGET eccodes_t_bufr_split_by_rdbSubtype
                      TYPE SCRIPT
                      CONDITION ENABLE_EXTRA_TESTS AND ECCODES_INSTALL_EXTRA_TOOLS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/bufr_split_by_rdbSubtype.sh
                      TEST_DEPENDS eccodes_download_bufrs )

    ecbuild_add_test( TARGET eccodes_t_codes_export_resource
                      TYPE SCRIPT
                      CONDITION ECCODES_INSTALL_EXTRA_TOOLS
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/codes_export_resource.sh )

    # Performance test
    # ecbuild_add_test( TARGET eccodes_t_grib_ecc-386
    #                  TYPE SCRIPT
    #                  CONDITION ENABLE_EXTRA_TESTS
    #                  COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/grib_ecc-386.sh
    #                  TEST_DEPENDS eccodes_download_gribs )
else()
    # No command line tools
    list(APPEND tests_no_tools
        unit_tests
        codes_get_string_small_buffer
        julian
        bufr_check_descriptors
        grib_sh_imag
        grib_2nd_order_numValues
        grib_sh_ieee64)

    foreach( test ${tests_no_tools} )
    ecbuild_add_test( TARGET  eccodes_t_${test}
                      TYPE    SCRIPT
                      LABELS  "sanity"
                      COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/${test}.sh )
    endforeach()

endif()


if( eccodes_HAVE_ECKIT_GEO AND eccodes_HAVE_GEOGRAPHY )
    target_link_libraries(grib_eckit_geo_projection eckit_geo)
    target_link_libraries(grib_eckit_geo_proj_string eckit_geo)
    target_link_libraries(grib_geo_iterator eckit_geo)

    # the gridSpec scripts are run with eckit::geo (they are disabled otherwise)
    foreach( _test grib_gridSpec grib_ecc-2317 grib_ecc-2319 )
        if( TEST eccodes_t_${_test} )
            set_property( TEST eccodes_t_${_test} APPEND PROPERTY ENVIRONMENT ECCODES_ECKIT_GEO=1 )
        endif()
    endforeach()

    # gridSpec (set/get) by gridType, see gridspec.h (sections of the test data skipped if not downloaded)
    foreach( _type regular_ll regular_gg reduced_gg reduced_ll healpix unstructured_grid sh lambert lambert_azimuthal_equal_area polar_stereographic mercator transverse_mercator albers space_view figure key )
        ecbuild_add_test( TARGET eccodes_t_gridspec_${_type}
                          SOURCES gridspec_${_type}.cc gridspec.h
                          LIBS eccodes eckit_geo
                          ARGS "${TESTS_DATA_DIR}"
                          ENVIRONMENT ECCODES_ECKIT_GEO=1 )
        if( ENABLE_EXTRA_TESTS )
            set_tests_properties( eccodes_t_gridspec_${_type} PROPERTIES DEPENDS eccodes_download_gridspec_gribs )
        endif()
    endforeach()

    # ECC-600: nearest neighbour for rotated lat/lon grids, without and with eckit::geo
    foreach( _eckit_geo 0 1 )
        ecbuild_add_test( TARGET eccodes_t_grib_nearest_rotated_eckit_geo_${_eckit_geo}
                          SOURCES grib_nearest_rotated.cc
                          CONDITION ENABLE_EXTRA_TESTS
                          LIBS eccodes eckit
                          TEST_DEPENDS eccodes_download_tigge_gribs
                          ARGS "${TESTS_DATA_DIR}"
                          ENVIRONMENT ECCODES_ECKIT_GEO=${_eckit_geo} )
    endforeach()
endif()

# The tests read the definitions and samples of the build tree, as include.ctest.sh
# does for the .sh ones: the compiled-in path is the install prefix, empty before install.
get_property( _eccodes_tests DIRECTORY PROPERTY TESTS )
if( _eccodes_tests )
    set_property( TEST ${_eccodes_tests} APPEND PROPERTY ENVIRONMENT
                  "ECCODES_DEFINITION_PATH=${CMAKE_BINARY_DIR}/${ECCODES_DEFINITION_SUFF}"
                  "ECCODES_SAMPLES_PATH=${CMAKE_BINARY_DIR}/${ECCODES_SAMPLES_SUFF}" )
endif()
