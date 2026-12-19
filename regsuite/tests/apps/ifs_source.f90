! (C) Copyright 2005- ECMWF.
!
! This software is licensed under the terms of the Apache Licence Version 2.0
! which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
!
! In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
! virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.

! Replicates the ecCodes usage of the IFS (https://github.com/ecmwf-ifs/ifs-source, CY50R2), with a
! check of the results. The key order of every sequence is the one of the sources.
!
! GRIB (module grib_api; every message is created from a sample, whose field is constant: setting
! packingType encodes the field again, and a constant field has bitsPerValue=0, so the bits per value
! are set after the packing type):
!   arpifs/module/grib_handles_mod.F90:96-104   templates from samples, keys set to missing,
!                                               tablesVersion = tablesVersionLatest
!   arpifs/dia/preset_grib_template.F90:107-312 local section, class, packingType, then the grid
!   arpifs/module/iostream_mix.F90:3888-5008    per field: IGRIB_CLONE, GRIB_CODE_MESSAGE,
!                                               GRIB_SET_PACKING, GRIB_SET_LEVELS, GRIB_SET_PARAMETER, values
!   arpifs/dia/grib_code_message.F90:66-204     type, GRIB_SET_TIME
!   arpifs/module/grib_utils_mod.F90:119-259    GRIB_SET_PARAMETER (product definition template of
!                                               chemical species and aerosols, paramId, chemId)
!   arpifs/module/grib_utils_mod.F90:261-345    GRIB_SET_LEVELS (typeOfLevel, level)
!   arpifs/module/grib_utils_mod.F90:347-439    GRIB_SET_PACKING (bitmapPresent, missingValue,
!                                               numberOfBitsContainingEachPackedValue, laplacianOperator, subSetJ/K/M)
!   arpifs/module/grib_utils_mod.F90:442-549    GRIB_SET_TIME (stepType, stepUnits, startStep, endStep)
!   prepdata/programs/sptogp.F90:476-530        grid-point field from a sample, GRIB_UTIL_SECTIONS_COPY
!   prepdata/programs/vod2uv.F90:460-497        the same, two fields in one message
!                                               (packingType before bitsPerValue: the corrected order)
!   prepdata/programs/gptosp.F90:445-506, uvtovod.F90:254-380, orfit.F90:209-232   spectral fields
!   prepdata/programs/interpo.F90:1701-1742     surface field with a bitmap from the sample gg_sfc
!   ifsaux/lfifa/src/fa/api/facgrm.F90:1015-1133  fields of FA files (grid_simple, grid_second_order,
!                                               grid_complex_spatial_differencing)
!   reading: IGRIB_GET_VALUE of integer, string and array keys (arpifs/module/iostream_mix.F90:4681-4866),
!   GRIB_GET_MESSAGE_SIZE / GRIB_COPY_MESSAGE / GRIB_NEW_FROM_MESSAGE (prepdata/mc_tools/svtools.F90:95-282),
!   GRIB_INDEX_* (prepdata/programs/GH_RH.F90), GRIB_KEYS_ITERATOR_* (arpifs/utility/grib_mars_keys.f90),
!   CODES_GRIB_FIND_NEAREST (wam/Buoy/bsdcol_off_line_eccodes.F)
!   arpifs/module/yom_grib_codes.F90            the paramIds NGRB* (file ifs_source_parameters.txt)
!
! BUFR (module eccodes):
!   wam/Buoy/get_BUO_from_bufrship_data.F:51-344        scalar keys of a message with one subset
!   wam/Alt/urabu5.F:146-211                            numericValues, bufrdcExpandedDescriptors
!   ifsobs/src/aux/bufr_file_mod.F90:43-131, ssa/sub/get_ostia_bufr.F90:189-240   a key of all subsets
!                                                       in an allocatable array
!   satrad/module/mod_screen_1c_bufrmsg.F90:122-307     radiances: read, extractSubsetList, clone,
!                                                       change, pack, write
!   satrad/module/bufr_screen_giirs_mod.F90:32-82, bufr_screen_visgeos_mod.F90:52-74   subsets
!                                                       extracted in a clone; a clone written unchanged
!   satrad/programs/bufr_screen_goes_lightning.F90:3270-3331   a new message from descriptors
!   odb/bufr2odb/b2o_option.F90:332, b2o_get.F90:455    constant arrays, attributes of keys
!
! Arguments: the ecCodes test data directory [parameter file [ifs_samples]]
!   parameter file: ifs_source_parameters.txt; ifs_samples: the samples of the IFS (gg_sfc, sh_sfc,
!   sh_ml of ifs_samples/grib1_mlgrib2) are in the samples path. ifs_source.sh runs the test with them.
!   "<file with paramId and stepType> generate" prints the parameter file.

program ifs_source_test
   use grib_api
   implicit none

   ! As in the IFS sources (the Fortran interface has no constants for them)
   integer, parameter :: GRIB_SECTION_PRODUCT = 1, GRIB_SECTION_LOCAL = 4
   real(kind=8), parameter :: missing = 9999.0d0
   integer, parameter :: ndgl = 96           ! Gaussian latitudes of the output grid
   integer, parameter :: nsmax = 42          ! spectral truncation of the output
   character(len=*), parameter :: outfile = 'ifs_source_f90.grib'
   character(len=*), parameter :: bufr_files(4) = [character(len=32) :: 'ifs_source_f90.1c.bufr', &
      'ifs_source_f90.subsets.bufr', 'ifs_source_f90.copy.bufr', 'ifs_source_f90.lightning.bufr']

   integer :: failures, checks, out_id, i, unit, ios
   logical :: have_ccsds
   character(len=1024) :: argument, dir

   failures = 0
   checks = 0
   if (command_argument_count() == 2) then
      call get_command_argument(2, argument)
      if (argument == 'generate') then     ! print the parameter file for the lines "paramId stepType" of the input
         call get_command_argument(1, argument)
         call parameters(trim(argument), .true.)
         stop
      end if
   end if
   if (command_argument_count() < 1) then
      write (0, *) 'ifs_source.f90: the first argument must be the data directory'
      stop 1
   end if
   call get_command_argument(1, dir)

   ! GRIB
   call grib_open_file(out_id, outfile, 'w')
   have_ccsds = packing_available('reduced_gg_pl_grib2', 'grid_ccsds')
   if (.not. have_ccsds) print *, 'grid_ccsds is not available: these cases are skipped'
   call model_grid_point('grid_simple')
   if (have_ccsds) call model_grid_point('grid_ccsds')
   call model_fields()
   call model_spectral()
   call sptogp(1)
   call sptogp(2)
   call spectral_tools(1, 'sh_ml_grib1', 'sh_sfc_grib1')
   call spectral_tools(2, 'sh_ml_grib2', 'sh_sfc_grib2')
   call fa_fields()
   call grib_close_file(out_id)
   call reading(outfile)
   if (command_argument_count() >= 2) then
      call get_command_argument(2, argument)
      call parameters(trim(argument), .false.)
   end if
   if (command_argument_count() >= 3) then
      ! The samples of the IFS: sh_ml is GRIB2, sh_sfc and gg_sfc are GRIB1
      call spectral_tools(2, 'sh_ml', 'sh_sfc')
      call ifs_surface_sample()
   end if

   ! BUFR
   call ship(trim(dir)//'/bufr/ship_13.bufr')
   call altimeter(trim(dir)//'/bufr/jaso_214.bufr')
   call key_of_all_subsets(trim(dir)//'/bufr/amsu_55.bufr')
   call radiances(trim(dir)//'/bufr/amsu_55.bufr', trim(bufr_files(1)))
   call extract_and_copy(trim(dir)//'/bufr/amsu_55.bufr', trim(bufr_files(2)), trim(bufr_files(3)))
   call new_message(trim(dir)//'/bufr/amsu_55.bufr', trim(bufr_files(4)))
   call winds(trim(dir)//'/bufr/amv2_87.bufr')

   ! The files that were written
   open (newunit=unit, file=outfile, status='old', iostat=ios)
   if (ios == 0) close (unit, status='delete')
   do i = 1, size(bufr_files)
      open (newunit=unit, file=trim(bufr_files(i)), status='old', iostat=ios)
      if (ios == 0) close (unit, status='delete')
   end do

   print '(a,i0,a,i0,a)', 'ifs_source.f90: ', checks, ' checks, ', failures, ' failed'
   if (failures > 0) stop 1
   write (0, *) 'ifs_source.f90: ok'

contains


   ! ------------------------------------------------------------------------------------------------
   ! 1. Model output, grid-point fields. The template is created once: the packing type is set on the
   !    sample, then the grid. Every field is a clone: bitmap, bits per value, values.
   subroutine model_grid_point(packing_type)
      character(len=*), intent(in) :: packing_type
      integer :: template, h, latest, bits(3), i, is_missing, version
      real(kind=8), allocatable :: values(:)
      character(len=64) :: label

      bits = [16, 12, 24]
      ! grib_handles_mod.F90
      call grib_new_from_samples(template, 'reduced_gg_sfc_grib2')
      call grib_set_missing(template, 'hoursAfterDataCutoff')
      call grib_set_missing(template, 'minutesAfterDataCutoff')
      call grib_set_missing(template, 'scaleFactorOfFirstFixedSurface')
      call grib_set_missing(template, 'scaledValueOfFirstFixedSurface')
      call grib_get(template, 'tablesVersionLatest', latest)
      call grib_set(template, 'tablesVersion', latest)
      ! preset_grib_template.F90
      call grib_set(template, 'packingType', packing_type)
      call grib_set(template, 'truncateDegrees', 1)
      call grib_set(template, 'numberOfPointsAlongAMeridian', ndgl)
      call grib_set(template, 'latitudeOfFirstGridPointInDegrees', 88.572d0)
      call grib_set(template, 'longitudeOfFirstGridPointInDegrees', 0)
      call grib_set(template, 'latitudeOfLastGridPointInDegrees', -88.572d0)
      call grib_set(template, 'longitudeOfLastGridPointInDegrees', 360.0d0 - 360.0d0/(2*ndgl))
      call grib_set(template, 'numberOfParallelsBetweenAPoleAndTheEquator', ndgl/2)
      call grib_set(template, 'gridType', 'reduced_gg')
      call grib_set(template, 'pl', reduced_pl())

      call field(values, sum(reduced_pl()), 'grid', .false.)
      do i = 1, size(bits)
         write (label, '(3a,i0,a)') 'model ', packing_type, ', ', bits(i), ' bits'
         call grib_clone(template, h)
         call grib_set(h, 'paramId', 130)
         ! GRIB_SET_PACKING
         call grib_set(h, 'numberOfBitsContainingEachPackedValue', bits(i))
         call grib_set(h, 'values', values)
         call check_message(h, label, packing_type, bits(i), .true., values)
         call grib_set(h, 'step', i)
         call grib_write(h, out_id)   ! for the reading checks
         call grib_get(h, 'tablesVersion', version)
         call check(version == latest, label, 'tablesVersion is not tablesVersionLatest')
         call grib_is_missing(h, 'hoursAfterDataCutoff', is_missing)
         call check(is_missing == 1, label, 'hoursAfterDataCutoff is not missing any more')
         call grib_release(h)
      end do

      ! A field with missing values: the bitmap, then the bits per value
      label = 'model '//packing_type//', bitmap'
      call field(values, sum(reduced_pl()), 'grid', .true.)
      call grib_clone(template, h)
      call grib_set(h, 'bitmapPresent', 1)
      call grib_set(h, 'missingValue', missing)
      call grib_set(h, 'numberOfBitsContainingEachPackedValue', 16)
      call grib_set(h, 'values', values)
      call check_message(h, label, packing_type, 16, .true., values)
      call grib_release(h)

      ! A constant field, and a field with values in a clone of the template after it
      label = 'model '//packing_type//', constant field'
      values = 273.15d0
      call grib_clone(template, h)
      call grib_set(h, 'numberOfBitsContainingEachPackedValue', 16)
      call grib_set(h, 'values', values)
      call check_message(h, label, packing_type, 0, .false., values)
      call grib_release(h)
      label = 'model '//packing_type//', after a constant field'
      call field(values, sum(reduced_pl()), 'grid', .false.)
      call grib_clone(template, h)
      call grib_set(h, 'numberOfBitsContainingEachPackedValue', 16)
      call grib_set(h, 'values', values)
      call check_message(h, label, packing_type, 16, .true., values)
      call grib_release(h)
      call grib_release(template)
   end subroutine model_grid_point

   ! ------------------------------------------------------------------------------------------------
   ! A field of the model output with all the keys, in the order of the IFS: the template of
   ! preset_grib_template.F90 (local section, class, packing type, grid); for every field a clone,
   ! GRIB_CODE_MESSAGE (type, GRIB_SET_TIME), GRIB_SET_PACKING (bitmap, bits per value),
   ! GRIB_SET_LEVELS, GRIB_SET_PARAMETER and the values (arpifs/module/iostream_mix.F90)
   subroutine model_fields()
      integer, parameter :: ncases = 11
      ! paramId, level as given to GRIB_SET_LEVELS, expected level
      integer, parameter :: codes(ncases) = [130, 129, 129, 167, 3073, 260360, 228228, 237167, 235326, 131, 402017]
      ! the paramId of the message: the chemical species is in chemId; u at 100 m stays u with the latest
      ! tables version (it was the parameter 100u, 228246, before the tables version 34)
      integer, parameter :: expected_params(ncases) = [130, 129, 129, 167, 3073, 260360, 228228, 237167, 235326, 131, 402000]
      integer, parameter :: levels(ncases) = [10, 50000, 50, 0, 0, 2, 0, 0, 0, 100, 5]
      integer, parameter :: expected_levels(ncases) = [10, 500, 50, 2, 0, 2, 0, 2, 0, 100, 5]
      character(len=2), parameter :: level_types(ncases) = ['ML', 'PL', 'PL', 'SF', 'SF', 'SF', 'SF', 'SF', 'SF', 'HL', 'ML']
      character(len=8), parameter :: step_types(ncases) = [character(len=8) :: 'instant', 'instant', 'instant', 'instant', &
         'instant', 'instant', 'accum', 'max', 'avg', 'instant', 'instant']
      ! the level of some parameters is part of their definition: setting paramId sets it (2t: 2 m above ground)
      character(len=24), parameter :: expected_level_types(ncases) = [character(len=24) :: 'hybrid', 'isobaricInhPa', &
         'isobaricInPa', 'heightAboveGround', 'lowCloudLayer', 'soilLayer', 'surface', 'heightAboveGround', &
         'entireAtmosphere', 'heightAboveGround', 'hybrid']
      integer, parameter :: seconds = 6*3600      ! step of the fields
      integer, parameter :: time_step = 600       ! of the model, in seconds
      integer :: templates(2), h, latest, i, k, status, found
      character(len=64) :: label, found_string
      character(len=32) :: packing
      real(kind=8), allocatable :: values(:)
      logical :: statistical

      packing = merge('grid_ccsds ', 'grid_simple', have_ccsds)
      do k = 1, 2       ! the classes od and mc (chemical species)
         call grib_new_from_samples(templates(k), 'reduced_gg_sfc_grib2')
         call grib_set_missing(templates(k), 'hoursAfterDataCutoff')
         call grib_set_missing(templates(k), 'minutesAfterDataCutoff')
         call grib_set_missing(templates(k), 'scaleFactorOfFirstFixedSurface')
         call grib_set_missing(templates(k), 'scaledValueOfFirstFixedSurface')
         call grib_get(templates(k), 'tablesVersionLatest', latest)
         call grib_set(templates(k), 'tablesVersion', latest)
         call grib_set(templates(k), 'generatingProcessIdentifier', 153)
         call grib_set(templates(k), 'setLocalDefinition', 1)
         call grib_set(templates(k), 'localDefinitionNumber', 1)
         call grib_set(templates(k), 'stream', 1001)
         call grib_set(templates(k), 'class', merge('od', 'mc', k == 1))
         call grib_set(templates(k), 'expver', '0001')
         call grib_set(templates(k), 'packingType', trim(packing))
         call grib_set(templates(k), 'truncateDegrees', 1)
         call grib_set(templates(k), 'numberOfPointsAlongAMeridian', ndgl)
         call grib_set(templates(k), 'latitudeOfFirstGridPointInDegrees', 88.572d0)
         call grib_set(templates(k), 'longitudeOfFirstGridPointInDegrees', 0)
         call grib_set(templates(k), 'latitudeOfLastGridPointInDegrees', -88.572d0)
         call grib_set(templates(k), 'longitudeOfLastGridPointInDegrees', 360.0d0 - 360.0d0/(2*ndgl))
         call grib_set(templates(k), 'numberOfParallelsBetweenAPoleAndTheEquator', ndgl/2)
         call grib_set(templates(k), 'gridType', 'reduced_gg')
         call grib_set(templates(k), 'pl', reduced_pl())
      end do
      call field(values, sum(reduced_pl()), 'grid', .false.)

      do i = 1, ncases
         write (label, '(a,i0,3a,i0)') 'model field ', codes(i), ' ', level_types(i), ' ', levels(i)
         call grib_clone(templates(merge(2, 1, codes(i) >= 400000 .and. codes(i) <= 499999)), h)

         ! GRIB_CODE_MESSAGE and GRIB_SET_TIME
         call grib_set(h, 'type', 'fc', status)
         call check(status == 0, label, 'type', status)
         call grib_set(h, 'timeRangeIndicator', 0, status)
         call check(status == 0, label, 'timeRangeIndicator', status)
         statistical = (step_types(i) /= 'instant')
         call grib_set(h, 'stepType', trim(step_types(i)), status)
         call check(status == 0, label, 'stepType', status)
         call grib_set(h, 'stepUnits', 's', status)
         call check(status == 0, label, 'stepUnits', status)
         if (statistical) then
            call grib_set(h, 'startStep', 0, status)
            call check(status == 0, label, 'startStep', status)
            call grib_set(h, 'timeIncrement', time_step, status)
            call check(status == 0, label, 'timeIncrement', status)
            call grib_set(h, 'indicatorOfUnitForTimeIncrement', 's', status)
            call check(status == 0, label, 'indicatorOfUnitForTimeIncrement', status)
         end if
         call grib_set(h, 'endStep', seconds, status)
         call check(status == 0, label, 'endStep', status)
         call grib_set(h, 'stepUnits', 'h', status)
         call check(status == 0, label, 'stepUnits h', status)

         ! GRIB_SET_PACKING
         call grib_set(h, 'numberOfBitsContainingEachPackedValue', 16)

         ! GRIB_SET_LEVELS
         select case (level_types(i))
         case ('SF')
            if (levels(i) == 0) then
               call grib_set(h, 'typeOfLevel', merge('lowCloudLayer', 'surface      ', codes(i) == 3073), status)
               call check(status == 0, label, 'typeOfLevel', status)
            else
               call grib_set(h, 'typeOfLevel', 'soilLayer', status)
               call check(status == 0, label, 'typeOfLevel', status)
               call grib_set(h, 'scaleFactorOfFirstFixedSurface', 0)
               call grib_set(h, 'scaledValueOfFirstFixedSurface', levels(i) - 1)
               call grib_set(h, 'scaleFactorOfSecondFixedSurface', 0)
               call grib_set(h, 'scaledValueOfSecondFixedSurface', levels(i))
               call grib_set(h, 'level', levels(i))
            end if
         case ('ML')
            call grib_set(h, 'typeOfLevel', 'hybrid', status)
            call check(status == 0, label, 'typeOfLevel', status)
            call grib_set(h, 'level', levels(i))
         case ('PL')
            if (levels(i) >= 100) then
               call grib_set(h, 'typeOfLevel', 'isobaricInhPa', status)
               call check(status == 0, label, 'typeOfLevel', status)
               call grib_set(h, 'level', levels(i)/100)
            else
               call grib_set(h, 'typeOfLevel', 'isobaricInPa', status)
               call check(status == 0, label, 'typeOfLevel', status)
               call grib_set(h, 'level', levels(i))
            end if
         case ('HL')
            call grib_set(h, 'typeOfLevel', 'heightAboveGround', status)
            call check(status == 0, label, 'typeOfLevel', status)
            call grib_set(h, 'level', levels(i))
         end select

         ! GRIB_SET_PARAMETER and the values
         call check(set_parameter(h, codes(i), found), label, 'the parameter cannot be set')
         call grib_set(h, 'values', values, status)
         call check(status == 0, label, 'setting the values failed', status)

         call check_message(h, label, trim(packing), 16, .true., values)
         call grib_get(h, 'paramId', found)
         call check(found == expected_params(i), label, 'paramId', found)
         call grib_get(h, 'typeOfLevel', found_string)
         call check(found_string == expected_level_types(i), label, 'typeOfLevel is '//trim(found_string))
         call grib_get(h, 'level', found)
         call check(found == expected_levels(i), label, 'level', found)
         call grib_get(h, 'stepType', found_string)
         call check(found_string == step_types(i), label, 'stepType is '//trim(found_string))
         call grib_get(h, 'endStep', found)
         call check(found == seconds/3600, label, 'endStep in hours', found)
         call grib_get(h, 'startStep', found)
         call check(found == merge(0, seconds/3600, statistical), label, 'startStep in hours', found)
         call grib_get(h, 'type', found_string)
         call check(found_string == 'fc', label, 'type is '//trim(found_string))
         call grib_get(h, 'class', found_string)
         call check(found_string == merge('mc', 'od', codes(i) >= 400000), label, 'class is '//trim(found_string))
         call grib_get(h, 'expver', found_string)
         call check(found_string == '0001', label, 'expver is '//trim(found_string))
         if (codes(i) >= 400000) then
            call grib_get(h, 'chemId', found)
            call check(found == mod(codes(i), 1000), label, 'chemId', found)
         end if
         call grib_release(h)
      end do
      call grib_release(templates(1))
      call grib_release(templates(2))
   end subroutine model_fields

   ! 1. Model output, spectral fields: the bits per value, the laplacian operator and the
   !    sub-truncation are set for every field
   subroutine model_spectral()
      integer :: template, h, subset
      real(kind=8), allocatable :: values(:)
      real(kind=8) :: operator

      call grib_new_from_samples(template, 'sh_sfc_grib2')
      call grib_set(template, 'packingType', 'spectral_complex')
      call grib_set(template, 'J', nsmax)
      call grib_set(template, 'K', nsmax)
      call grib_set(template, 'M', nsmax)

      call field(values, (nsmax + 1)*(nsmax + 2), 'spectral', .false.)
      call grib_clone(template, h)
      call grib_set(h, 'paramId', 130)
      call grib_set(h, 'numberOfBitsContainingEachPackedValue', 16)
      call grib_set(h, 'laplacianOperator', 0.5d0)
      call grib_set(h, 'subSetJ', 10)
      call grib_set(h, 'subSetK', 10)
      call grib_set(h, 'subSetM', 10)
      call grib_set(h, 'values', values)
      call check_message(h, 'model spectral_complex', 'spectral_complex', 16, .true., values)
      call grib_get(h, 'subSetJ', subset)
      call check(subset == 10, 'model spectral_complex', 'subSetJ is not the one that was set', subset)
      ! computeLaplacianOperator is 1 by default: the operator of the message is fitted to the values
      call grib_get(h, 'laplacianOperator', operator)
      print '(a,f8.4)', 'model spectral_complex: laplacianOperator of the message: ', operator
      call grib_release(h)
      call grib_release(template)
   end subroutine model_spectral

   ! ------------------------------------------------------------------------------------------------
   ! 2. sptogp.F90 and vod2uv.F90: the grid of the sample is set, then packingType and bitsPerValue,
   !    then the product and local sections of the spectral field are copied; vod2uv.F90 sets two
   !    fields (u and v) one after the other in the same message.
   subroutine sptogp(edition)
      integer, intent(in) :: edition
      integer :: kind, sample, spectral, out, status
      character(len=32) :: sample_name, spectral_name, packing, expected
      character(len=128) :: label
      real(kind=8), allocatable :: values(:)
      real(kind=4), allocatable :: values4(:)

      write (sample_name, '(a,i1)') 'reduced_gg_pl_grib', edition
      write (spectral_name, '(a,i1)') 'sh_ml_grib', edition
      packing = 'grid_ccsds'
      ! GRIB1 has no CCSDS packing: setting it is not an error and leaves grid_simple
      expected = merge('grid_ccsds ', 'grid_simple', edition == 2)
      if (edition == 2 .and. .not. have_ccsds) then
         packing = 'grid_simple'
         expected = 'grid_simple'
      end if
      call field(values, sum(reduced_pl()), 'grid', .false.)
      allocate (values4(size(values)))
      values4 = real(values, 4)

      do kind = 4, 8, 4          ! the values as real(4) and as real(8) (JPRB)
            write (label, '(a,i1,a,i1)') 'sptogp GRIB', edition, ', real', kind
            call grib_new_from_samples(spectral, trim(spectral_name))
            call grib_new_from_samples(sample, trim(sample_name))
            call grib_set_missing(sample, 'Ni')
            call grib_set_missing(sample, 'iDirectionIncrement')
            call grib_set(sample, 'pl', reduced_pl())
            call grib_set(sample, 'Nj', ndgl)
            call grib_set(sample, 'N', ndgl/2)
            call grib_set(sample, 'latitudeOfFirstGridPointInDegrees', 88.572d0)
            call grib_set(sample, 'latitudeOfLastGridPointInDegrees', -88.572d0)
            call grib_set(sample, 'longitudeOfLastGridPointInDegrees', 360.0d0 - 360.0d0/(2*ndgl))
            call grib_set(sample, 'longitudeOfFirstGridPointInDegrees', 0.0d0)
            call grib_set(sample, 'resolutionAndComponentFlags', 0)
            call grib_set(sample, 'packingType', trim(packing), status)
            call check(status == 0, label, 'setting packingType failed')
            call grib_set(sample, 'bitsPerValue', 16)
            call grib_util_sections_copy(spectral, sample, GRIB_SECTION_PRODUCT + GRIB_SECTION_LOCAL, out, status)
            call check(status == 0, label, 'grib_util_sections_copy failed')

            call grib_set(out, 'shortName', 'u')
            if (kind == 4) then
               call grib_set(out, 'values', values4, status)
            else
               call grib_set(out, 'values', values, status)
            end if
            call check(status == 0, label, 'setting the values failed')
            call check_message(out, label, trim(expected), 16, .true., values)

            ! vod2uv.F90: the second field in the same message
            call grib_set(out, 'shortName', 'v')
            values = -values
            values4 = -values4
            if (kind == 4) then
               call grib_set(out, 'values', values4, status)
            else
               call grib_set(out, 'values', values, status)
            end if
            call check(status == 0, label, 'setting the values of the second field failed')
            call check_message(out, trim(label)//', second field', trim(expected), 16, .true., values)
            values = -values
            values4 = -values4

            call grib_release(sample)
            call grib_release(spectral)
            call grib_release(out)
      end do
   end subroutine sptogp

   ! ------------------------------------------------------------------------------------------------
   ! 3. gptosp.F90 and uvtovod.F90: the truncation and the laplacian operator are set in the sample,
   !    the product and local sections come from a grid-point field. orfit.F90: the bits per value
   !    are set before the truncation.
   subroutine spectral_tools(edition, sample_ml, sample_sfc)
      integer, intent(in) :: edition              ! of sample_ml
      character(len=*), intent(in) :: sample_ml, sample_sfc
      integer :: sample, grid, out, status
      character(len=32) :: grid_name
      character(len=64) :: label
      real(kind=8), allocatable :: values(:)

      write (grid_name, '(a,i1)') 'reduced_gg_pl_grib', edition
      call field(values, (nsmax + 1)*(nsmax + 2), 'spectral', .false.)

      label = 'gptosp '//sample_ml
      call grib_new_from_samples(grid, trim(grid_name))
      call grib_new_from_samples(sample, sample_ml)
      call grib_set(sample, 'J', nsmax)
      call grib_set(sample, 'K', nsmax)
      call grib_set(sample, 'M', nsmax)
      call grib_set(sample, 'JS', 10)
      call grib_set(sample, 'KS', 10)
      call grib_set(sample, 'MS', 10)
      call grib_set(sample, 'computeLaplacianOperator', 1)
      call grib_set(sample, 'laplacianOperator', 0.5d0)
      call grib_util_sections_copy(grid, sample, GRIB_SECTION_PRODUCT + GRIB_SECTION_LOCAL, out, status)
      call check(status == 0, label, 'grib_util_sections_copy failed')
      call grib_set(out, 'computeLaplacianOperator', 1)
      call grib_set(out, 'laplacianOperator', 0.5d0)
      call grib_set(out, 'paramId', 130)
      call grib_set(out, 'values', values, status)
      call check(status == 0, label, 'setting the values failed')
      ! The samples have 16 bits per value
      call check_message(out, label, 'spectral_complex', 16, .true., values)
      call grib_release(sample)
      call grib_release(grid)
      call grib_release(out)

      label = 'orfit '//sample_sfc
      call grib_new_from_samples(sample, sample_sfc)
      call grib_set(sample, 'date', 20261217)
      call grib_set(sample, 'gridType', 'sh')
      call grib_set(sample, 'numberOfBitsContainingEachPackedValue', 16)
      call grib_set(sample, 'pentagonalResolutionParameterJ', nsmax)
      call grib_set(sample, 'pentagonalResolutionParameterK', nsmax)
      call grib_set(sample, 'pentagonalResolutionParameterM', nsmax)
      call grib_set(sample, 'laplacianOperator', 0.5d0)
      call grib_set(sample, 'subSetJ', 10)
      call grib_set(sample, 'subSetK', 10)
      call grib_set(sample, 'subSetM', 10)
      call grib_set(sample, 'paramId', 129)
      call grib_set(sample, 'level', 0)
      call grib_set(sample, 'values', values, status)
      call check(status == 0, label, 'setting the values failed')
      call check_message(sample, label, 'spectral_complex', 16, .true., values)
      call grib_release(sample)
   end subroutine spectral_tools

   ! ------------------------------------------------------------------------------------------------
   ! 4. facgrm.F90: a clone of a sample, bitsPerValue, packingType, optimizeScaleFactor=1, the bitmap,
   !    numberOfDataPoints, the values. For complex packing with spatial differencing: the packing
   !    type, then the bits per value, and no optimizeScaleFactor (for this packing it means "use the
   !    scale factors of the message": the bits per value would be ignored)
   subroutine fa_fields()
      character(len=32), parameter :: samples(2) = [character(len=32) :: 'regular_ll_pl_grib2', 'reduced_gg_ml_grib2']
      character(len=32), parameter :: packings(2) = [character(len=32) :: 'grid_simple', 'grid_second_order']
      integer :: is, ip, undef, sample, h, n, status
      character(len=128) :: label
      real(kind=8), allocatable :: values(:)

      do is = 1, size(samples)
         call grib_new_from_samples(sample, trim(samples(is)))
         call grib_get(sample, 'numberOfPoints', n)
         do undef = 0, 1
            call field(values, n, 'grid', undef == 1)
            do ip = 1, size(packings)
               write (label, '(5a,i1)') 'FA ', trim(packings(ip)), ', ', trim(samples(is)), ', missing values: ', undef
               call grib_clone(sample, h)
               call grib_set(h, 'bitsPerValue', 16)
               call grib_set(h, 'packingType', trim(packings(ip)))
               call grib_set(h, 'optimizeScaleFactor', 1)
               if (undef == 1) then
                  call grib_set(h, 'bitmapPresent', 1)
                  call grib_set(h, 'missingValue', missing)
               end if
               call grib_set(h, 'numberOfDataPoints', n)
               call grib_set(h, 'values', values, status)
               call check(status == 0, label, 'setting the values failed')
               call check_message(h, label, trim(packings(ip)), 16, .true., values)
               call grib_release(h)
            end do

            write (label, '(3a,i1)') 'FA grid_complex_spatial_differencing, ', trim(samples(is)), ', missing values: ', undef
            call grib_clone(sample, h)
            call grib_set(h, 'packingType', 'grid_complex_spatial_differencing')
            call grib_set(h, 'orderOfSpatialDifferencing', 2)
            call grib_set(h, 'bitsPerValue', 16)
            if (undef == 1) then
               call grib_set(h, 'bitmapPresent', 1)
               call grib_set(h, 'missingValue', missing)
            end if
            call grib_set(h, 'numberOfDataPoints', n)
            call grib_set(h, 'values', values, status)
            call check(status == 0, label, 'setting the values failed')
            ! bitsPerValue of this packing is the width of the group references: not compared
            call check_message(h, label, 'grid_complex_spatial_differencing', 16, .false., values)
            call grib_release(h)
         end do
         call grib_release(sample)
      end do
   end subroutine fa_fields

   ! ------------------------------------------------------------------------------------------------
   ! Reading the fields that model_grid_point() wrote (paramId 130, steps 1 to 3, bits 16, 12, 24,
   ! once or twice: grid_simple and grid_ccsds), the way the IFS reads fields
   subroutine reading(path)
      character(len=*), intent(in) :: path
      integer :: ifile, h, h2, status, n, count, i, k, idx, number_of_steps, kiter, bits_expected(3), nearest_index
      integer :: param, step, date, npoints, nj, plsize, nfound
      integer(kind=kindOfSize_t) :: message_size
      character(len=1), allocatable :: message(:)
      character(len=12) :: grid12        ! lengths of the variables as in the IFS
      character(len=20) :: grid20, short20
      character(len=8) :: step8
      character(len=5) :: short5
      character(len=32) :: level_type, key_name
      character(len=64) :: label
      integer, allocatable :: pl(:), steps(:)
      real(kind=8), allocatable :: values(:), expected(:), values2(:)
      real(kind=4), allocatable :: values4(:)
      real(kind=8) :: lat, lon, nearest_lat, nearest_lon, value, distance
      logical :: has_param

      bits_expected = [16, 12, 24]
      call field(expected, sum(reduced_pl()), 'grid', .false.)
      call grib_open_file(ifile, path, 'r')
      call grib_count_in_file(ifile, count)
      call check(count == merge(6, 3, have_ccsds), 'reading', 'wrong number of messages in the file', count)

      do k = 1, count
         write (label, '(a,i0)') 'reading message ', k
         call grib_new_from_file(ifile, h, status)
         call check(status == 0, label, 'grib_new_from_file failed', status)
         if (status /= 0) exit

         ! Integer keys
         call grib_get(h, 'paramId', param)
         call grib_get(h, 'step', step)
         call grib_get(h, 'dataDate', date)
         call grib_get(h, 'numberOfPoints', npoints)
         call grib_get(h, 'Nj', nj)
         call grib_get(h, 'bitsPerValue', i)
         call check(param == 130, label, 'paramId', param)
         call check(step == mod(k - 1, 3) + 1, label, 'step', step)
         if (step < 1 .or. step > 3) exit
         call check(date > 19000000, label, 'dataDate', date)
         call check(npoints == size(expected), label, 'numberOfPoints', npoints)
         call check(nj == ndgl, label, 'Nj', nj)
         call check(i == bits_expected(step), label, 'bitsPerValue', i)

         ! String keys
         call grib_get(h, 'gridType', grid12)
         call grib_get(h, 'gridType', grid20)
         call grib_get(h, 'stepType', step8)
         call grib_get(h, 'shortName', short20)
         call grib_get(h, 'shortName', short5)
         call grib_get(h, 'typeOfLevel', level_type)
         call check(grid12 == 'reduced_gg' .and. grid20 == 'reduced_gg', label, 'gridType is '//grid20)
         call check(step8 == 'instant', label, 'stepType is '//step8)
         call check(short20 == 't' .and. short5 == 't', label, 'shortName is '//short20)
         call check(level_type == 'surface', label, 'typeOfLevel is '//trim(level_type))
         call grib_is_missing(h, 'hoursAfterDataCutoff', i)
         call check(i == 1, label, 'hoursAfterDataCutoff is not missing')
         call grib_is_missing(h, 'Ni', i)
         call check(i == 1, label, 'Ni of a reduced grid is not missing')

         ! Arrays: pl, and the values as real(8) and real(4)
         call grib_get_size(h, 'pl', plsize)
         call check(plsize == ndgl, label, 'size of pl', plsize)
         allocate (pl(plsize))
         call grib_get(h, 'pl', pl)
         call check(all(pl == reduced_pl()), label, 'pl is not the one that was set')
         call grib_get_size(h, 'values', n)
         call check(n == size(expected), label, 'size of values', n)
         allocate (values(n), values4(n))
         call grib_get(h, 'values', values)
         call grib_get(h, 'values', values4)
         call check(maxval(abs(values - expected)) <= 2*(maxval(expected) - minval(expected))/2.0d0**bits_expected(step), &
                    label, 'the values are not the ones that were set')
         call check(all(values4 == real(values, 4)), label, 'the real(4) values are not the real(8) values')

         ! A copy of the message and a clone decode to the same values
         call grib_get_message_size(h, message_size)
         allocate (message(message_size))
         call grib_copy_message(h, message)
         call grib_new_from_message(h2, message, status)
         call check(status == 0, label, 'grib_new_from_message failed', status)
         allocate (values2(n))
         call grib_get(h2, 'values', values2)
         call check(all(values2 == values), label, 'the copy of the message has other values')
         call grib_release(h2)
         call grib_clone(h, h2)
         call grib_get(h2, 'values', values2)
         call check(all(values2 == values), label, 'the clone has other values')
         call grib_release(h2)

         ! The nearest grid point: its value is the value at the index that is returned
         lat = 45.3d0
         lon = 10.2d0
         call grib_find_nearest(h, .false., lat, lon, nearest_lat, nearest_lon, value, distance, nearest_index, status)
         call check(status == 0, label, 'grib_find_nearest failed', status)
         if (status == 0) then
            call check(nearest_index >= 0 .and. nearest_index < n, label, 'index of the nearest point', nearest_index)
            call check(value == values(nearest_index + 1), label, 'the value of the nearest point is not values(index)')
            call check(distance < 300.0d0 .and. abs(nearest_lat - lat) < 2.0d0, label, 'the nearest point is too far away')
         end if

         ! The keys of the mars namespace
         call grib_keys_iterator_new(h, kiter, 'mars')
         nfound = 0
         has_param = .false.
         do
            call grib_keys_iterator_next(kiter, status)
            if (status /= GRIB_SUCCESS) exit
            call grib_keys_iterator_get_name(kiter, key_name)
            nfound = nfound + 1
            if (key_name == 'param') has_param = .true.
         end do
         call grib_keys_iterator_delete(kiter)
         call check(nfound >= 5 .and. has_param, label, 'keys of the mars namespace', nfound)

         deallocate (pl, values, values4, values2, message)
         call grib_release(h)
      end do
      call grib_close_file(ifile)

      ! The index of the file
      call grib_index_create(idx, path, 'paramId,step', status)
      call check(status == 0, 'index', 'grib_index_create failed', status)
      call grib_index_get_size(idx, 'step', number_of_steps)
      call check(number_of_steps == 3, 'index', 'number of steps', number_of_steps)
      allocate (steps(number_of_steps))
      call grib_index_get(idx, 'step', steps)
      call grib_index_select(idx, 'paramId', 130)
      do i = 1, number_of_steps
         call grib_index_select(idx, 'step', steps(i))
         nfound = 0
         do
            call grib_new_from_index(idx, h, status)
            if (status /= GRIB_SUCCESS) exit
            call grib_get(h, 'step', step)
            call check(step == steps(i), 'index', 'a message of another step was selected', step)
            nfound = nfound + 1
            call grib_release(h)
         end do
         call check(nfound == merge(2, 1, have_ccsds), 'index', 'number of messages of a step', nfound)
      end do
      call grib_index_release(idx)
   end subroutine reading

   ! ------------------------------------------------------------------------------------------------
   ! The parameters of the IFS: lines "paramId stepType g1 g2 shortName" (see grib_ifs_parameters.txt).
   ! GRIB2 as the model does it: the step type (GRIB_SET_TIME), then the parameter (GRIB_SET_PARAMETER)
   ! in a clone of the template; GRIB1: the step type and paramId in the sample.
   ! generate: print the lines of the file for the parameters and step types of the input
   subroutine parameters(path, generate)
      character(len=*), intent(in) :: path
      logical, intent(in) :: generate
      character(len=256) :: line, short_name, found_name, step_type, names(2)
      character(len=64) :: label
      integer :: unit, ios, param, expected(2), edition, templates(2), h, status, tested, latest, param_set
      logical :: ok(2)

      tested = 0
      open (newunit=unit, file=path, status='old', action='read', iostat=ios)
      call check(ios == 0, 'parameters', 'cannot open '//path)
      if (ios /= 0) return
      ! The templates of the model (preset_grib_template.F90): the local section with the class.
      ! Chemical species and aerosols are split into paramId and chemId in the class mc
      do edition = 1, 2
         call grib_new_from_samples(templates(edition), 'reduced_gg_sfc_grib2')
         call grib_get(templates(edition), 'tablesVersionLatest', latest)
         call grib_set(templates(edition), 'tablesVersion', latest)
         call grib_set(templates(edition), 'setLocalDefinition', 1)
         call grib_set(templates(edition), 'localDefinitionNumber', 1)
         call grib_set(templates(edition), 'stream', 1001)
         call grib_set(templates(edition), 'class', merge('od', 'mc', edition == 1))
      end do
      do
         read (unit, '(a)', iostat=ios) line
         if (ios /= 0) exit
         if (len_trim(line) == 0 .or. line(1:1) == '#') cycle
         expected = 0
         short_name = '-'
         if (generate) then
            read (line, *, iostat=ios) param, step_type
         else
            read (line, *, iostat=ios) param, step_type, expected, short_name
         end if
         call check(ios == 0, 'parameters', 'cannot read the line '//trim(line))
         if (ios /= 0) cycle

         names = '-'
         do edition = 1, 2
            if (edition == 1) then
               call grib_new_from_samples(h, 'GRIB1')
               call grib_set(h, 'stepType', trim(step_type), status)
               call grib_set(h, 'paramId', param, status)
               if (status == 0) call grib_get(h, 'paramId', status)
               ok(1) = (status == param)
            else
               call grib_clone(templates(merge(2, 1, param >= 400000 .and. param <= 499999)), h)
               call grib_set(h, 'stepType', trim(step_type), status)
               ok(2) = (status == 0)
               if (ok(2)) ok(2) = set_parameter(h, param, param_set)
               if (ok(2)) then
                  call grib_get(h, 'paramId', status)
                  ok(2) = (status == param_set)
               end if
            end if
            if (ok(edition)) call grib_get(h, 'shortName', names(edition))
            call grib_release(h)
         end do
         found_name = merge(names(2), names(1), ok(2))

         if (generate) then
            print '(i0,1x,a,2(1x,i1),1x,a)', param, trim(step_type), merge(1, 0, ok(1)), merge(1, 0, ok(2)), trim(found_name)
         else
            do edition = 1, 2
               if (expected(edition) /= 1) cycle
               write (label, '(a,i0,a,i1)') 'paramId ', param, ' in GRIB', edition
               call check(ok(edition), label, 'cannot be set any more')
               tested = tested + 1
            end do
            if (any(expected == 1 .and. ok)) then
               write (label, '(a,i0)') 'paramId ', param
               call check(found_name == short_name, label, 'shortName is '//trim(found_name)//', expected '//trim(short_name))
            end if
         end if
      end do
      close (unit)
      call grib_release(templates(1))
      call grib_release(templates(2))
      if (.not. generate) then
         print '(a,i0,a)', 'parameters: ', tested, ' set and read'
         call check(tested > 900, 'parameters', 'too few parameters in the file', tested)
      end if
   end subroutine parameters

   ! GRIB_SET_PARAMETER of arpifs/module/grib_utils_mod.F90 for a GRIB2 message (without the simulated
   ! satellite images): the product definition template of chemical species, aerosols and optical
   ! properties, then paramId and chemId. Returns whether all keys could be set.
   function set_parameter(h, code, param_set) result(ok)
      integer, intent(in) :: h, code
      integer, intent(out) :: param_set         ! the paramId that was set (without the chemical species)
      logical :: ok
      integer, parameter :: lidar_params(6) = [462922, 458231, 460923, 461922, 475231, 475922]   ! JPAERLISI_PARAMID
      integer, parameter :: lidar_wavelengths(7) = [355, 532, 1064, 910, 340, 440, 800]         ! JPAERLISI_WVL
      integer :: param, chem, wavelength, index_of_wavelength, status, found, eps

      ok = .false.
      param = code
      param_set = code
      chem = 0
      wavelength = 0
      if (param > 999999) then
         index_of_wavelength = mod(param, 1000)
         param = param/1000
         if (.not. any(param == lidar_params) .or. index_of_wavelength > size(lidar_wavelengths)) return
         wavelength = lidar_wavelengths(index_of_wavelength)
      end if

      select case (param)
      case (400000:434999, 438001:499999)      ! NGRBMINCHEM to NGRBMAXCHEM
         chem = mod(param, 1000)
         param = param - chem
         if (param == 457000 .and. wavelength == 0) wavelength = 550     ! NGRBAOD
         if (wavelength > 0) then
            call grib_set(h, 'productDefinitionTemplateNumber', 48, status); if (status /= 0) return
            call grib_set(h, 'typeOfWavelengthInterval', 11, status); if (status /= 0) return
            call grib_set(h, 'scaleFactorOfFirstWavelength', 9, status); if (status /= 0) return
            call grib_set(h, 'scaledValueOfFirstWavelength', wavelength, status); if (status /= 0) return
         else if (param == 444000 .or. param == 445000) then             ! NGRBWDFLX, NGRBDDFLX
            call grib_set(h, 'productDefinitionTemplateNumber', 42, status); if (status /= 0) return
         else if (chem < 900) then
            call grib_set(h, 'productDefinitionTemplateNumber', 40, status); if (status /= 0) return
         else
            call grib_set(h, 'productDefinitionTemplateNumber', 50, status); if (status /= 0) return
         end if
         if (param == 403000 .or. param == 434000) then                  ! NGRBFLXO
            call grib_set(h, 'productDefinitionTemplateNumber', 78, status); if (status /= 0) return
         end if
         call grib_set(h, 'paramId', param, status); if (status /= 0) return
         call grib_set(h, 'chemId', chem, status); if (status /= 0) return
         call grib_get(h, 'chemId', found, status)
         if (status /= 0 .or. found /= chem) return
      case (228083, 228084, 228085)            ! NGRBINEE, NGRBIGPP, NGRBIREC
         eps = 0
         call grib_get(h, 'eps', eps, status)
         call grib_set(h, 'productDefinitionTemplateNumber', merge(41, 40, eps == 1), status); if (status /= 0) return
         call grib_set(h, 'paramId', param, status); if (status /= 0) return
      case (228080, 228081, 228082, 233032, 233033, 233034, 233035, 235062, 235063, 235064)
         ! NGRBNEE, NGRBGPP, NGRBREC, NGRBTIVIEOZ, NGRBTIVINOZ, NGRBTIVIOZD, NGRBTIVISOZ, NGRBMCDNEEF, NGRBMCDGPPF, NGRBMCDERF
         eps = 0
         call grib_get(h, 'eps', eps, status)
         call grib_set(h, 'productDefinitionTemplateNumber', merge(43, 42, eps == 1), status); if (status /= 0) return
         call grib_set(h, 'paramId', param, status); if (status /= 0) return
      case default
         call grib_set(h, 'paramId', param, status); if (status /= 0) return
      end select
      param_set = param
      ok = .true.
   end function set_parameter

   ! ------------------------------------------------------------------------------------------------
   ! The surface sample of the IFS (gg_sfc, GRIB1), as in prepdata/programs/interpo.F90: a clone,
   ! the parameter, the missing value and the bitmap, the values
   subroutine ifs_surface_sample()
      integer :: sample, h, n, status
      real(kind=8), allocatable :: values(:)

      call grib_new_from_samples(sample, 'gg_sfc')
      call grib_clone(sample, h)
      call grib_get(h, 'numberOfPoints', n)
      call field(values, n, 'grid', .true.)
      call grib_set(h, 'paramId', 31)
      call grib_set(h, 'typeOfLevel', 'surface')
      call grib_set(h, 'level', 0)
      call grib_set(h, 'missingValue', missing)
      call grib_set(h, 'bitmapPresent', 1)
      call grib_set(h, 'values', values, status)
      call check(status == 0, 'interpo gg_sfc', 'setting the values failed', status)
      call grib_get(h, 'bitsPerValue', n)
      call check_message(h, 'interpo gg_sfc', 'grid_simple', n, .true., values)
      call grib_release(h)
      call grib_release(sample)
   end subroutine ifs_surface_sample

   ! ------------------------------------------------------------------------------------------------
   ! The message must have the packing type, the bits per value (if exact_bits) and decode to the
   ! values that were set, with the precision of 'bits' bits per value (bits = 0: only the number of
   ! values and the missing values are compared; for a constant field the values must be exact)
   subroutine check_message(h, label, packing_type, bits, exact_bits, expected)
      integer, intent(in) :: h, bits
      character(len=*), intent(in) :: label, packing_type
      logical, intent(in) :: exact_bits
      real(kind=8), intent(in) :: expected(:)
      character(len=64) :: found_packing
      integer :: found_bits, n, i, wrong_missing
      real(kind=8), allocatable :: decoded(:)
      real(kind=8) :: vmin, vmax, error, tolerance
      logical :: constant

      call grib_get(h, 'packingType', found_packing)
      call check(trim(found_packing) == packing_type, label, 'packingType is '//trim(found_packing)//', expected '//packing_type)
      call grib_get(h, 'bitsPerValue', found_bits)
      if (exact_bits) then
         call check(found_bits == bits, label, 'bitsPerValue is not the number that was set', found_bits)
      end if

      call grib_set(h, 'missingValue', missing)
      call grib_get_size(h, 'values', n)
      call check(n == size(expected), label, 'wrong number of values', n)
      if (n /= size(expected)) return
      allocate (decoded(n))
      call grib_get(h, 'values', decoded)

      vmin = huge(vmin)
      vmax = -huge(vmax)
      error = 0
      wrong_missing = 0
      do i = 1, n
         if (expected(i) == missing .or. decoded(i) == missing) then
            if (expected(i) /= decoded(i)) wrong_missing = wrong_missing + 1
         else
            vmin = min(vmin, expected(i))
            vmax = max(vmax, expected(i))
            error = max(error, abs(expected(i) - decoded(i)))
         end if
      end do
      call check(wrong_missing == 0, label, 'missing values are not where they were set', wrong_missing)

      constant = (vmax == vmin)
      if (constant) then
         tolerance = 1d-6*max(abs(vmax), 1d0)   ! the reference value is a real(4) number
      else if (bits > 0) then
         if (index(packing_type, 'spectral') > 0) then
            ! Spectral complex packing scales the coefficients with the laplacian operator
            tolerance = 4*max(abs(vmax), abs(vmin))/2.0d0**bits
         else
            tolerance = 2*(vmax - vmin)/2.0d0**bits
         end if
      else
         tolerance = huge(tolerance)
      end if
      if (bits == 0 .and. .not. constant) then
         print '(a,a,i0,a,es9.2,a)', trim(label), ': bitsPerValue=', found_bits, ', largest error=', error, ' (not checked)'
         return
      end if
      print '(a,a,i0,a,es9.2,a,es9.2)', trim(label), ': bitsPerValue=', found_bits, ', largest error=', error, ', tolerance=', tolerance
      call check(error <= tolerance, label, 'the decoded values differ from the values that were set')
   end subroutine check_message

   subroutine check(condition, label, what, number)
      logical, intent(in) :: condition
      character(len=*), intent(in) :: label, what
      integer, intent(in), optional :: number

      checks = checks + 1
      if (condition) return
      failures = failures + 1
      if (present(number)) then
         print '(5a,i0,a)', 'FAILED: ', trim(label), ': ', what, ' (', number, ')'
      else
         print '(4a)', 'FAILED: ', trim(label), ': ', what
      end if
   end subroutine check

   ! Values of a field: a smooth grid-point field (about 218 to 283), or the coefficients of a spectral
   ! field with triangular truncation nsmax (for m = 0..nsmax, n = m..nsmax: real and imaginary part),
   ! which decrease with the total wave number n; with_missing: every 17th value is missing
   subroutine field(values, n, kind_of_field, with_missing)
      real(kind=8), allocatable, intent(out) :: values(:)
      integer, intent(in) :: n
      character(len=*), intent(in) :: kind_of_field
      logical, intent(in) :: with_missing
      integer :: i, m, k

      allocate (values(n))
      if (kind_of_field == 'grid') then
         do i = 1, n
            values(i) = 250.0d0 + 30.0d0*sin(real(i, 8)*0.01d0) + 2.0d0*cos(real(i, 8)*0.37d0) + 0.5d0*noise(i)
            if (with_missing .and. mod(i, 17) == 3) values(i) = missing
         end do
      else
         i = 0
         do m = 0, nsmax
            do k = m, nsmax
               values(i + 1) = 1000.0d0*(noise(i + 1) - 0.5d0)/real(1 + k, 8)**2
               values(i + 2) = merge(0.0d0, 1000.0d0*(noise(i + 2) - 0.5d0)/real(1 + k, 8)**2, m == 0)
               i = i + 2
            end do
         end do
      end if
   end subroutine field

   ! A number between 0 and 1 for the index i (the same on every platform)
   function noise(i) result(r)
      integer, intent(in) :: i
      real(kind=8) :: r

      r = real(mod(i*7919, 10007), 8)/10007.0d0
   end function noise

   ! Number of points of the latitudes of a reduced Gaussian grid
   function reduced_pl() result(pl)
      integer :: pl(ndgl)
      integer :: i

      do i = 1, ndgl
         pl(i) = 20 + 4*min(i, ndgl + 1 - i)
      end do
   end function reduced_pl

   ! Whether a packing type can be set (e.g. grid_ccsds needs libaec or the ecpack_ccsds library)
   function packing_available(sample, packing_type) result(available)
      character(len=*), intent(in) :: sample, packing_type
      logical :: available
      integer :: h, status
      character(len=64) :: found

      call grib_new_from_samples(h, sample)
      call grib_set(h, 'bitsPerValue', 16)
      call grib_set(h, 'packingType', packing_type, status)
      found = ''
      call grib_get(h, 'packingType', found, status)
      available = (trim(found) == packing_type)
      call grib_release(h)
   end function packing_available

   ! ================================================================================================
   ! BUFR
   ! ================================================================================================


   ! ------------------------------------------------------------------------------------------------
   ! 1. A buoy or ship report: scalar keys with a status, missing values by comparison
   subroutine ship(path)
      use eccodes
      character(len=*), intent(in) :: path
      integer :: ifile, ibufr, iret, istatus, ival, count
      character(len=200) :: sval
      real(kind=8) :: rval

      count = 0
      call codes_open_file(ifile, path, 'r')
      call codes_bufr_new_from_file(ifile, ibufr, iret)
      do while (iret /= CODES_END_OF_FILE)
         count = count + 1
         call codes_set(ibufr, 'skipExtraKeyAttributes', 1)
         call codes_set(ibufr, 'unpack', 1)
         call codes_get(ibufr, 'shipOrMobileLandStationIdentifier', sval, status=istatus)
         call check(istatus == 0 .and. trim(sval) == '45025', 'ship', 'station identifier is '//trim(sval), istatus)
         call codes_get(ibufr, 'latitude', rval, status=istatus)
         call check(istatus == 0 .and. abs(rval - 47.0d0) < 1d-6, 'ship', 'latitude', istatus)
         call codes_get(ibufr, 'longitude', rval, status=istatus)
         call check(istatus == 0 .and. abs(rval + 88.4d0) < 1d-6, 'ship', 'longitude', istatus)
         call codes_get(ibufr, 'year', ival, status=istatus)
         call check(istatus == 0 .and. ival == 2012, 'ship', 'year', ival)
         call codes_get(ibufr, 'month', ival, status=istatus)
         call check(istatus == 0 .and. ival == 10, 'ship', 'month', ival)
         call codes_get(ibufr, 'day', ival, status=istatus)
         call check(istatus == 0 .and. ival == 30, 'ship', 'day', ival)
         call codes_get(ibufr, 'pressureReducedToMeanSeaLevel', rval, status=istatus)
         call check(istatus == 0 .and. abs(rval - 102700.0d0) < 1d-3, 'ship', 'pressureReducedToMeanSeaLevel', istatus)
         call codes_get(ibufr, 'oceanographicWaterTemperature', rval, status=istatus)
         call check(istatus == 0 .and. abs(rval - 283.7d0) < 1d-6, 'ship', 'oceanographicWaterTemperature', istatus)
         ! Not reported: the key is missing or the value is the missing value
         call codes_get(ibufr, 'airTemperature', rval, status=istatus)
         call check(istatus /= 0 .or. rval == CODES_MISSING_DOUBLE, 'ship', 'airTemperature is not missing', istatus)
         call codes_get(ibufr, 'windDirection', ival, status=istatus)
         call check(istatus /= 0 .or. ival == CODES_MISSING_LONG, 'ship', 'windDirection is not missing', istatus)
         ! A key that does not exist in the message, with its occurrence
         call codes_get(ibufr, '#2#heightOfSwellWaves', rval, status=istatus)
         call check(istatus /= 0 .or. rval == CODES_MISSING_DOUBLE, 'ship', '#2#heightOfSwellWaves is not missing', istatus)
         call codes_release(ibufr)
         call codes_bufr_new_from_file(ifile, ibufr, iret)
      end do
      call codes_close_file(ifile)
      call check(count == 1, 'ship', 'number of messages', count)
   end subroutine ship

   ! ------------------------------------------------------------------------------------------------
   ! 2. Altimeter data: all values of all subsets and the expanded descriptors
   subroutine altimeter(path)
      use eccodes
      character(len=*), intent(in) :: path
      integer :: ifile, ibufr, iret, number_of_subsets, kelem, isub
      integer, allocatable :: descriptors(:)
      real(kind=8), allocatable :: dvalues(:), latitude(:)
      logical :: found

      call codes_open_file(ifile, path, 'r', iret)
      call check(iret == 0, 'altimeter', 'codes_open_file', iret)
      call codes_bufr_new_from_file(ifile, ibufr, iret)
      call check(iret == 0, 'altimeter', 'codes_bufr_new_from_file', iret)
      call codes_set(ibufr, 'unpack', 1, iret)
      call check(iret == 0, 'altimeter', 'unpack', iret)
      call codes_get(ibufr, 'bufrdcExpandedDescriptors', descriptors, iret)
      call check(iret == 0 .and. size(descriptors) > 0, 'altimeter', 'bufrdcExpandedDescriptors', iret)
      call codes_get(ibufr, 'numberOfSubsets', number_of_subsets, iret)
      call check(iret == 0 .and. number_of_subsets == 128, 'altimeter', 'numberOfSubsets', number_of_subsets)
      call codes_get(ibufr, 'numericValues', dvalues, iret)
      call check(iret == 0, 'altimeter', 'numericValues', iret)
      call check(mod(size(dvalues), number_of_subsets) == 0, 'altimeter', 'size of numericValues', size(dvalues))
      kelem = size(dvalues)/number_of_subsets
      call check(kelem == size(descriptors), 'altimeter', 'values of a subset and number of descriptors', kelem)
      ! The latitude of every subset is among the values of the subset
      call codes_get(ibufr, 'latitude', latitude, iret)
      call check(iret == 0 .and. size(latitude) == number_of_subsets, 'altimeter', 'latitude', size(latitude))
      found = .true.
      do isub = 1, number_of_subsets
         if (.not. any(dvalues((isub - 1)*kelem + 1:isub*kelem) == latitude(isub))) found = .false.
      end do
      call check(found, 'altimeter', 'the latitude is not among the values of its subset')
      call codes_release(ibufr, iret)
      call codes_close_file(ifile)
   end subroutine altimeter

   ! ------------------------------------------------------------------------------------------------
   ! 3. The number of messages, a key of all subsets in an allocatable array, missing values replaced
   subroutine key_of_all_subsets(path)
      use eccodes
      character(len=*), intent(in) :: path
      integer :: ifile, ibufr, rc, n_messages
      real(kind=8), allocatable :: tmp_data(:)

      call codes_open_file(ifile, path, 'r', rc)
      call codes_count_in_file(ifile, n_messages)
      call check(n_messages == 1, 'key of all subsets', 'number of messages', n_messages)
      call codes_bufr_new_from_file(ifile, ibufr, rc)
      call codes_set(ibufr, 'unpack', 1, rc)
      call check(rc == 0, 'key of all subsets', 'unpack', rc)
      call codes_get(ibufr, 'latitude', tmp_data, rc)
      call check(rc == 0 .and. size(tmp_data) == 128, 'key of all subsets', 'latitude', size(tmp_data))
      where (tmp_data == CODES_MISSING_DOUBLE) tmp_data = -2147483647.0d0
      call check(abs(tmp_data(1) - 9.61734d0) < 1d-6, 'key of all subsets', 'first latitude')
      call check(all(abs(tmp_data) <= 90.0d0), 'key of all subsets', 'a latitude is out of range')
      deallocate (tmp_data)
      call codes_get(ibufr, 'thisKeyDoesNotExist', tmp_data, rc)
      call check(rc /= 0, 'key of all subsets', 'a key that does not exist was read')
      call codes_release(ibufr)
      call codes_close_file(ifile)
   end subroutine key_of_all_subsets

   ! ------------------------------------------------------------------------------------------------
   ! 4. Radiances (mod_screen_1c_bufrmsg.F90): read, extract subsets, clone, change, pack, write
   subroutine radiances(path, outpath)
      use eccodes
      character(len=*), intent(in) :: path, outpath
      integer, parameter :: nselected = 5
      integer :: selected(nselected) = [2, 3, 30, 64, 128]
      integer :: ifile, ofile, ibufr, obufr, iret, nsubsets, iaux, isat, sub_category, nchannels, i, defined
      integer, allocatable :: issi(:), ifov(:), lines(:), found_int(:)
      real(kind=8), allocatable :: lat(:), lon(:), zenith(:), aux(:), bt(:, :), found(:)
      character(len=64) :: key

      call codes_open_file(ifile, path, 'r')
      call codes_open_file(ofile, outpath, 'w')
      call codes_bufr_new_from_file(ifile, ibufr, iret)

      ! constructor_bufrmsg
      call codes_set(ibufr, 'unpack', 1)
      call codes_get(ibufr, 'numberOfSubsets', nsubsets)
      call check(nsubsets == 128, 'radiances', 'numberOfSubsets', nsubsets)
      call codes_get(ibufr, '#1#centre', iaux, iret)
      call check(iret == 0 .or. iret == CODES_NOT_FOUND, 'radiances', '#1#centre', iret)
      call codes_get(ibufr, 'satelliteIdentifier', isat)
      call check(isat == 784, 'radiances', 'satelliteIdentifier', isat)
      allocate (issi(nsubsets), ifov(nsubsets), lines(nsubsets), lat(nsubsets), lon(nsubsets), zenith(nsubsets))
      call codes_get(ibufr, 'satelliteSensorIndicator', issi, iret)
      call check(iret == 0 .and. all(issi == 3), 'radiances', 'satelliteSensorIndicator', iret)
      call codes_get(ibufr, 'satelliteInstruments', found_int, iret)
      call check(iret == CODES_NOT_FOUND, 'radiances', 'satelliteInstruments is not in this message', iret)
      call codes_get(ibufr, 'dataSubCategory', sub_category)
      call check(sub_category == 55, 'radiances', 'dataSubCategory', sub_category)
      call codes_get(ibufr, 'fieldOfViewNumber', ifov)
      call check(all(ifov(1:4) == [2, 3, 4, 5]) .and. ifov(30) == 1, 'radiances', 'fieldOfViewNumber')
      call codes_get(ibufr, 'scanLineNumber', lines)
      call check(lines(1) == 10 .and. lines(30) == 11, 'radiances', 'scanLineNumber')
      call codes_get(ibufr, 'latitude', lat)
      call codes_get(ibufr, 'longitude', lon)
      call codes_get(ibufr, 'satelliteZenithAngle', zenith)
      call check(abs(lat(1) - 9.61734d0) < 1d-6 .and. abs(zenith(1) - 51.75d0) < 1d-6, 'radiances', 'latitude or zenith angle')

      ! get_bttable_value: '#i#brightnessTemperature' of every channel, in an array that is allocated for
      ! all subsets: a value that is the same in all subsets (e.g. a channel without data) fills the array
      nchannels = 0
      allocate (aux(nsubsets))
      do
         write (key, '(a,i0,a)') '#', nchannels + 1, '#brightnessTemperature'
         aux = -7.0d0
         call codes_get(ibufr, trim(key), aux, iret)
         if (iret /= CODES_SUCCESS) exit
         nchannels = nchannels + 1
         call check(size(aux) == nsubsets, 'radiances', 'size of '//trim(key), size(aux))
         call check(count(aux == -7.0d0) == 0, 'radiances', 'values of '//trim(key)//' that were not set', count(aux == -7.0d0))
      end do
      call check(nchannels == 19, 'radiances', 'number of channels', nchannels)
      allocate (bt(nchannels, nsubsets))
      do i = 1, nchannels
         write (key, '(a,i0,a)') '#', i, '#brightnessTemperature'
         call codes_get(ibufr, trim(key), aux)
         bt(i, :) = aux
      end do
      deallocate (aux)
      ! The same for an integer key that is the same in all subsets
      allocate (found_int(nsubsets))
      found_int = -7
      call codes_get(ibufr, 'satelliteIdentifier', found_int, iret)
      call check(iret == 0 .and. size(found_int) == nsubsets .and. all(found_int == 784), 'radiances', &
                 'satelliteIdentifier in an array of all subsets', size(found_int))
      deallocate (found_int)
      call check(all(bt == CODES_MISSING_DOUBLE .or. (bt > 100.0d0 .and. bt < 350.0d0)), 'radiances', &
                 'a brightness temperature is out of range')

      ! clone_write_bufrmsg: the selected subsets, with brightness temperatures changed by 1 K
      call codes_set(ibufr, 'extractSubsetList', selected)
      call codes_set(ibufr, 'doExtractSubsets', 1)
      call codes_clone(ibufr, obufr)
      call codes_set(obufr, 'unpack', 1)
      call codes_set(obufr, 'dataSubCategory', sub_category)
      call codes_set(obufr, 'rdbSubtype', sub_category)
      call codes_set(obufr, 'scanLineNumber', lines(selected))
      call codes_is_defined(ibufr, 'satelliteAntennaCorrectionsVersionNumber', defined)
      call check(defined == 1, 'radiances', 'satelliteAntennaCorrectionsVersionNumber is not defined')
      call codes_is_defined(ibufr, 'satelliteSensorIndicator', defined)
      if (defined == 1) call codes_set(obufr, 'satelliteSensorIndicator', issi(selected))
      do i = 1, nchannels
         write (key, '(a,i0,a)') '#', i, '#brightnessTemperature'
         aux = bt(i, selected)
         where (aux /= CODES_MISSING_DOUBLE) aux = aux + 1.0d0
         call codes_set(obufr, trim(key), aux)
         deallocate (aux)
      end do
      call codes_set(obufr, 'pack', 1)
      call codes_write(obufr, ofile)
      call codes_release(obufr)
      call codes_release(ibufr)
      call codes_close_file(ifile)
      call codes_close_file(ofile)

      ! The message that was written
      call codes_open_file(ifile, outpath, 'r')
      call codes_bufr_new_from_file(ifile, ibufr, iret)
      call check(iret == 0, 'radiances', 'the written message cannot be read', iret)
      call codes_set(ibufr, 'unpack', 1, iret)
      call check(iret == 0, 'radiances', 'unpack of the written message', iret)
      call codes_get(ibufr, 'numberOfSubsets', nsubsets)
      call check(nsubsets == nselected, 'radiances', 'numberOfSubsets of the written message', nsubsets)
      call codes_get(ibufr, 'latitude', found)
      call check(size(found) == nselected, 'radiances', 'size of latitude in the written message', size(found))
      if (size(found) == nselected) call check(all(abs(found - lat(selected)) < 1d-9), 'radiances', 'latitude of the written message')
      call codes_get(ibufr, 'fieldOfViewNumber', found_int)
      if (size(found_int) == nselected) call check(all(found_int == ifov(selected)), 'radiances', 'fieldOfViewNumber of the written message')
      do i = 1, nchannels, 6
         write (key, '(a,i0,a)') '#', i, '#brightnessTemperature'
         call codes_get(ibufr, trim(key), found)
         aux = bt(i, selected)
         where (aux /= CODES_MISSING_DOUBLE) aux = aux + 1.0d0
         call check(size(found) == nselected, 'radiances', 'size of '//trim(key)//' in the written message', size(found))
         if (size(found) == nselected) call check(all(abs(found - aux) < 1d-6), 'radiances', trim(key)//' of the written message')
         deallocate (aux)
      end do
      call codes_release(ibufr)
      call codes_close_file(ifile)
   end subroutine radiances

   ! ------------------------------------------------------------------------------------------------
   ! 5. bufr_screen_giirs_mod.F90: subsets extracted in a clone and written without packing;
   !    bufr_screen_visgeos_mod.F90: a clone written without changes
   subroutine extract_and_copy(path, outpath, copypath)
      use eccodes
      character(len=*), intent(in) :: path, outpath, copypath
      integer :: ifile, ofile, cfile, ibufr, obufr, iret, nsubsets, n_keep, i
      integer, allocatable :: fov(:), keep(:), found(:)
      integer(kind=kindOfSize_t) :: size_in, size_copy
      character(len=1), allocatable :: message_in(:), message_copy(:)

      call codes_open_file(ifile, path, 'r')
      call codes_open_file(ofile, outpath, 'w')
      call codes_open_file(cfile, copypath, 'w')
      call codes_bufr_new_from_file(ifile, ibufr, iret)

      call codes_clone(ibufr, obufr)
      call codes_write(obufr, cfile)        ! the unchanged copy
      call codes_set(ibufr, 'skipExtraKeyAttributes', 1)
      call codes_set(ibufr, 'unpack', 1)
      call codes_set(obufr, 'skipExtraKeyAttributes', 1)
      call codes_set(obufr, 'unpack', 1)
      call codes_get(ibufr, 'numberOfSubsets', nsubsets)
      call codes_get(ibufr, 'fieldOfViewNumber', fov)
      allocate (keep(nsubsets))
      n_keep = 0
      do i = 1, nsubsets
         if (fov(i) >= 14 .and. fov(i) <= 17) then       ! the fields of view near nadir
            n_keep = n_keep + 1
            keep(n_keep) = i
         end if
      end do
      call codes_set(obufr, 'extractSubsetList', keep(:n_keep))
      call codes_set(obufr, 'doExtractSubsets', 1)
      call codes_write(obufr, ofile)
      call codes_get_message_size(ibufr, size_in)
      allocate (message_in(size_in))
      call codes_copy_message(ibufr, message_in)
      call codes_release(ibufr)
      call codes_release(obufr)
      call codes_close_file(ifile)
      call codes_close_file(ofile)
      call codes_close_file(cfile)

      call codes_open_file(ifile, outpath, 'r')
      call codes_bufr_new_from_file(ifile, ibufr, iret)
      call check(iret == 0, 'extract', 'the written message cannot be read', iret)
      call codes_set(ibufr, 'unpack', 1, iret)
      call check(iret == 0, 'extract', 'unpack of the written message', iret)
      call codes_get(ibufr, 'numberOfSubsets', nsubsets)
      call check(nsubsets == n_keep .and. n_keep > 0, 'extract', 'numberOfSubsets of the written message', nsubsets)
      call codes_get(ibufr, 'fieldOfViewNumber', found)
      call check(size(found) == n_keep, 'extract', 'size of fieldOfViewNumber', size(found))
      if (size(found) == n_keep) call check(all(found == fov(keep(:n_keep))), 'extract', 'fieldOfViewNumber of the written message')
      call codes_release(ibufr)
      call codes_close_file(ifile)

      call codes_open_file(ifile, copypath, 'r')
      call codes_bufr_new_from_file(ifile, ibufr, iret)
      call codes_get_message_size(ibufr, size_copy)
      call check(size_copy == size_in, 'copy', 'the size of the copy differs', int(size_copy))
      allocate (message_copy(size_copy))
      call codes_copy_message(ibufr, message_copy)
      if (size_copy == size_in) call check(all(message_copy == message_in), 'copy', 'the copy differs from the message')
      call codes_release(ibufr)
      call codes_close_file(ifile)
   end subroutine extract_and_copy

   ! ------------------------------------------------------------------------------------------------
   ! 6. bufr_screen_goes_lightning.F90: the number of subsets is set in a message that was read, the
   !    clone gets new descriptors, the keys are set, the message is packed and written
   subroutine new_message(path, outpath)
      use eccodes
      character(len=*), intent(in) :: path, outpath
      integer, parameter :: nsub = 4
      integer, parameter :: desc(20) = [1007, 2019, 2020, 5077, 6043, 1033, 1034, 5001, 6001, 301011, 301012, 4007, 33003, &
                                         4024, 20124, 8090, 201148, 20129, 201000, 20142]
      integer :: ifile, ofile, ibufr_in, ibufr_out, status, i, found
      integer :: years(nsub), months(nsub), days(nsub), hours(nsub), minutes(nsub), scales(nsub)
      real(kind=8) :: seconds(nsub), lons(nsub), lats(nsub), density(nsub), efficiency(nsub)
      integer, allocatable :: found_ints(:)
      real(kind=8), allocatable :: found_reals(:)

      do i = 1, nsub
         years(i) = 2026; months(i) = 12; days(i) = 17; hours(i) = 12; minutes(i) = 10*i
         seconds(i) = 1.5d0*i
         lats(i) = -10.0d0 + 2.5d0*i
         lons(i) = 20.0d0 + 0.25d0*i
         scales(i) = -3
         density(i) = 100.0d0*i
         efficiency(i) = 50.0d0 + 10.0d0*i     ! percent
      end do

      call codes_open_file(ofile, outpath, 'w', status)
      call codes_open_file(ifile, path, 'r', status)
      call codes_bufr_new_from_file(ifile, ibufr_in, status)
      call codes_set(ibufr_in, 'numberOfSubsets', nsub)
      ! The IFS reads a lightning message here. This test has none: the tables version of the message
      ! that is read is set to one that has the descriptors
      call codes_set(ibufr_in, 'masterTablesVersionNumber', 41)
      call codes_clone(ibufr_in, ibufr_out, status)
      call check(status == 0, 'new message', 'codes_clone', status)
      call codes_set(ibufr_out, 'unexpandedDescriptors', desc, status)
      call check(status == 0, 'new message', 'unexpandedDescriptors', status)
      call codes_set(ibufr_out, 'unpack', 1, status)
      call check(status == 0, 'new message', 'unpack', status)
      call codes_set(ibufr_out, 'satelliteIdentifier', 271, status)
      call check(status == 0, 'new message', 'satelliteIdentifier', status)
      call codes_set(ibufr_out, 'satelliteInstruments', 619, status)
      call check(status == 0, 'new message', 'satelliteInstruments', status)
      call codes_set(ibufr_out, 'satelliteClassification', 241, status)
      call check(status == 0, 'new message', 'satelliteClassification', status)
      call codes_set(ibufr_out, 'subSatellitePointLatitude', 0.0d0, status)
      call check(status == 0, 'new message', 'subSatellitePointLatitude', status)
      call codes_set(ibufr_out, 'subSatellitePointLongitude', -75.2d0, status)
      call check(status == 0, 'new message', 'subSatellitePointLongitude', status)
      call codes_set(ibufr_out, 'centre', 98, status)
      call check(status == 0, 'new message', 'centre', status)
      call codes_set(ibufr_out, 'subCentre', 0, status)
      call check(status == 0, 'new message', 'subCentre', status)
      call codes_set(ibufr_out, 'dataCategory', 3, status)
      call check(status == 0, 'new message', 'dataCategory', status)
      call codes_set(ibufr_out, 'dataSubCategory', 80, status)
      call check(status == 0, 'new message', 'dataSubCategory', status)
      call codes_set(ibufr_out, 'year', years, status)
      call check(status == 0, 'new message', 'year', status)
      call codes_set(ibufr_out, 'month', months, status)
      call codes_set(ibufr_out, 'day', days, status)
      call codes_set(ibufr_out, 'hour', hours, status)
      call codes_set(ibufr_out, 'minute', minutes, status)
      call check(status == 0, 'new message', 'minute', status)
      call codes_set(ibufr_out, 'secondsWithinAMinuteMicrosecond', seconds, status)
      call check(status == 0, 'new message', 'secondsWithinAMinuteMicrosecond', status)
      call codes_set(ibufr_out, 'localYear', 2026, status)
      call codes_set(ibufr_out, 'localMonth', 12, status)
      call codes_set(ibufr_out, 'localDay', 17, status)
      call codes_set(ibufr_out, 'localHour', 12, status)
      call codes_set(ibufr_out, 'localMinute', 0, status)
      call codes_set(ibufr_out, 'localSecond', 0, status)
      call check(status == 0, 'new message', 'localSecond', status)
      call codes_set(ibufr_out, 'typicalYearOfCentury', 26, status)
      call codes_set(ibufr_out, 'typicalMonth', 12, status)
      call codes_set(ibufr_out, 'typicalDay', 17, status)
      call codes_set(ibufr_out, 'typicalHour', 12, status)
      call codes_set(ibufr_out, 'typicalMinute', 0, status)
      call codes_set(ibufr_out, 'typicalSecond', 0, status)
      call check(status == 0, 'new message', 'typicalSecond', status)
      call codes_set(ibufr_out, 'longitude', lons, status)
      call check(status == 0, 'new message', 'longitude', status)
      call codes_set(ibufr_out, 'latitude', lats, status)
      call check(status == 0, 'new message', 'latitude', status)
      call codes_set(ibufr_out, 'timePeriod', 1, status)
      call check(status == 0, 'new message', 'timePeriod', status)
      call codes_set(ibufr_out, 'lightningStrokeOrFlash', 2, status)
      call check(status == 0, 'new message', 'lightningStrokeOrFlash', status)
      call codes_set(ibufr_out, 'decimalScaleOfFollowingSignificands', scales, status)
      call check(status == 0, 'new message', 'decimalScaleOfFollowingSignificands', status)
      call codes_set(ibufr_out, 'lightningDensityStrokeFlashOrEvent', density, status)
      call check(status == 0, 'new message', 'lightningDensityStrokeFlashOrEvent', status)
      call codes_set(ibufr_out, 'lightningDetectionEfficiency', efficiency, status)
      call check(status == 0, 'new message', 'lightningDetectionEfficiency', status)
      call codes_set(ibufr_out, 'qualityInformation', 0, status)
      call check(status == 0, 'new message', 'qualityInformation', status)
      call codes_set(ibufr_out, 'pack', 1, status)
      call check(status == 0, 'new message', 'pack', status)
      call codes_write(ibufr_out, ofile, status)
      call check(status == 0, 'new message', 'codes_write', status)
      call codes_release(ibufr_out)
      call codes_release(ibufr_in)
      call codes_close_file(ifile)
      call codes_close_file(ofile)

      call codes_open_file(ifile, outpath, 'r')
      call codes_bufr_new_from_file(ifile, ibufr_in, status)
      call check(status == 0, 'new message', 'the written message cannot be read', status)
      call codes_set(ibufr_in, 'unpack', 1, status)
      call check(status == 0, 'new message', 'unpack of the written message', status)
      call codes_get(ibufr_in, 'numberOfSubsets', found)
      call check(found == nsub, 'new message', 'numberOfSubsets', found)
      call codes_get(ibufr_in, 'unexpandedDescriptors', found_ints)
      call check(size(found_ints) == size(desc), 'new message', 'number of descriptors', size(found_ints))
      if (size(found_ints) == size(desc)) call check(all(found_ints == desc), 'new message', 'the descriptors differ')
      call codes_get(ibufr_in, 'satelliteIdentifier', found)
      call check(found == 271, 'new message', 'satelliteIdentifier', found)
      call codes_get(ibufr_in, 'latitude', found_reals)
      call check(size(found_reals) == nsub, 'new message', 'size of latitude', size(found_reals))
      if (size(found_reals) == nsub) call check(all(abs(found_reals - lats) < 1d-5), 'new message', 'latitude')
      call codes_get(ibufr_in, 'longitude', found_reals)
      if (size(found_reals) == nsub) call check(all(abs(found_reals - lons) < 1d-5), 'new message', 'longitude')
      call codes_get(ibufr_in, 'minute', found_ints)
      if (size(found_ints) == nsub) call check(all(found_ints == minutes), 'new message', 'minute')
      call codes_get(ibufr_in, 'lightningDensityStrokeFlashOrEvent', found_reals)
      call check(size(found_reals) == nsub, 'new message', 'size of lightningDensityStrokeFlashOrEvent', size(found_reals))
      if (size(found_reals) == nsub) call check(all(abs(found_reals - density) < 1d-6*density), 'new message', 'lightning density')
      call codes_get(ibufr_in, 'lightningDetectionEfficiency', found_reals)
      if (size(found_reals) == nsub) call check(all(abs(found_reals - efficiency) < 0.5d0), 'new message', 'detection efficiency')
      call codes_release(ibufr_in)
      call codes_close_file(ifile)
   end subroutine new_message

   ! ------------------------------------------------------------------------------------------------
   ! 7. odb/bufr2odb: constant arrays, a key of all subsets and the confidence attribute of a key
   subroutine winds(path)
      use eccodes
      character(len=*), intent(in) :: path
      integer :: ifile, ibufr, iret, nsubsets, compressed, sub_category
      integer, allocatable :: confidence(:), descriptors(:), satellite(:)
      real(kind=8), allocatable :: speed(:)

      call codes_bufr_multi_element_constant_arrays_on()
      call codes_open_file(ifile, path, 'r')
      call codes_bufr_new_from_file(ifile, ibufr, iret)
      call codes_get(ibufr, 'dataSubCategory', sub_category)
      call check(sub_category == 87, 'winds', 'dataSubCategory', sub_category)
      call codes_get(ibufr, 'compressedData', compressed)
      call codes_get(ibufr, 'numberOfSubsets', nsubsets)
      call check(nsubsets == 128, 'winds', 'numberOfSubsets', nsubsets)
      call codes_get(ibufr, 'unexpandedDescriptors', descriptors, iret)
      call check(iret == 0 .and. size(descriptors) > 0, 'winds', 'unexpandedDescriptors', iret)
      call codes_set(ibufr, 'unpack', 1, iret)
      call check(iret == 0, 'winds', 'unpack', iret)
      ! With constant arrays a key that is the same in all subsets has one value per subset
      call codes_get(ibufr, 'satelliteIdentifier', satellite, iret)
      call check(iret == 0 .and. size(satellite) == nsubsets, 'winds', 'size of satelliteIdentifier', size(satellite))
      call codes_get(ibufr, '#1#windSpeed', speed, iret)
      call check(iret == 0 .and. size(speed) == nsubsets, 'winds', 'size of #1#windSpeed', size(speed))
      if (size(speed) == nsubsets) call check(all(abs(speed(1:3) - [11.6d0, 13.4d0, 9.0d0]) < 1d-6), 'winds', '#1#windSpeed')
      call codes_get(ibufr, '#1#windSpeed->percentConfidence', confidence, iret)
      call check(iret == 0 .and. size(confidence) == nsubsets, 'winds', 'size of the confidence', size(confidence))
      if (iret == 0) call check(all(confidence == CODES_MISSING_LONG .or. (confidence >= 0 .and. confidence <= 100)), 'winds', &
                                'a confidence is out of range')
      call codes_release(ibufr)
      call codes_close_file(ifile)
      call codes_bufr_multi_element_constant_arrays_off()
   end subroutine winds

end program ifs_source_test
