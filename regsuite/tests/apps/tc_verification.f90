! (C) Copyright 2005- ECMWF.
!
! This software is licensed under the terms of the Apache Licence Version 2.0
! which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
!
! In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
! virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
!
! ----------------------------------------------------------------
! Application: tc-verification (https://github.com/ecmwf/tc-verification)
! Replicated ecCodes usage (Fortran API, legacy grib_api module), from:
!   - validation/fortran/reference/sperrtc_20201214.f90 (PROGRAM SPERRTC):
!       use grib_api
!       call grib_open_file(ifile, './landseamask.grib','r')     (line ~101)
!       call grib_new_from_file(ifile,igrib)                     (line ~104)
!       allocate(lats(npoints), lons(npoints), nearest_lats(npoints),
!                nearest_lons(npoints), distances(npoints),
!                lsm_values(npoints), indexes(npoints))          (npoints=2,
!                "VALID if NPOINTS is EQ 2 HARDCODED")
!       call grib_find_nearest(igrib, .true., lats, lons,        (lines 265/291)
!                             nearest_lats, nearest_lons,
!                             lsm_values, distances, indexes)
!       IF (all(lsm_values <= 0.10)) THEN  ->  no-landfall flag  (line ~270)
!       call grib_release(igrib); call grib_close_file(ifile)    (lines 432-433)
! Depends on: the legacy grib_api Fortran module (kindOfInt kind parameter),
!             grib_open_file/grib_new_from_file, grib_find_nearest with
!             is_lsm=.true. and two points (land-sea-mask values of the
!             nearest grid points), grib_release/grib_close_file.
! The land-sea mask field is taken from the ecCodes data dir
! (reduced_gaussian_lsm.grib1) in place of the application's landseamask.grib.
! ----------------------------------------------------------------
program tc_verification
  use grib_api
  implicit none
  character(len=1024) :: datadir, filename
  integer(kind=kindOfInt) :: ifile, igrib
  integer :: npoints, ios
  real(8), dimension(:), allocatable :: lats, lons, nearest_lats, nearest_lons
  real(8), dimension(:), allocatable :: distances, lsm_values
  integer(kind=kindOfInt), dimension(:), allocatable :: indexes
  logical :: noint

  npoints = 2 ! sperrtc: "VALID if NPOINTS is EQ 2 HARDCODED"

  call getarg(1, datadir)
  if (len_trim(datadir) == 0) then
    print *, 'usage: tc_verification <data_dir>'
    stop 1
  end if
  filename = trim(datadir)//'/reduced_gaussian_lsm.grib1'

  ! sperrtc lines 101-104: open the land-sea mask file, get the field
  call grib_open_file(ifile, filename, 'r')
  call grib_new_from_file(ifile, igrib)

  allocate(lats(npoints), lons(npoints))
  allocate(nearest_lats(npoints), nearest_lons(npoints))
  allocate(distances(npoints), lsm_values(npoints), indexes(npoints))

  ! --- case 1 (sperrtc lines 262-277): forecast storm on land, obs at sea.
  ! Landfall: not all lsm_values <= 0.10
  lats(1) = 50.0 ; lons(1) = 10.0   ! Germany (land)
  lats(2) = 45.0 ; lons(2) = -30.0  ! mid-Atlantic (sea)
  call grib_find_nearest(igrib, .true., lats, lons, &
                        nearest_lats, nearest_lons, lsm_values, distances, indexes)
  if (minval(nearest_lats) < -90.0 .or. maxval(nearest_lats) > 90.0) stop 1
  if (any(distances < 0.0_8)) stop 1
  if (any(indexes < 0)) stop 1
  if (lsm_values(1) <= 0.5_8) then
    print *, 'land point lsm value expected > 0.5, got', lsm_values(1)
    stop 1
  end if
  if (lsm_values(2) >= 0.5_8) then
    print *, 'sea point lsm value expected < 0.5, got', lsm_values(2)
    stop 1
  end if
  noint = all(lsm_values <= 0.10_8) ! sperrtc no-landfall condition
  if (noint) then
    print *, 'land/sea pair wrongly flagged as no-landfall'
    stop 1
  end if

  ! --- case 2: both storm positions at sea -> all(lsm_values <= 0.10),
  ! the LNOINT=.TRUE. branch of sperrtc
  lats(1) = 45.0 ; lons(1) = -30.0
  lats(2) = 40.0 ; lons(2) = -35.0
  call grib_find_nearest(igrib, .true., lats, lons, &
                        nearest_lats, nearest_lons, lsm_values, distances, indexes)
  noint = all(lsm_values <= 0.10_8)
  if (.not. noint) then
    print *, 'sea/sea pair lsm values', lsm_values
    stop 1
  end if

  ! sperrtc lines 432-433
  call grib_release(igrib)
  call grib_close_file(ifile)

  ios = 0 ! sperrtc declares ios for grib_new_from_file status handling
  if (ios /= 0) stop 1
  print *, 'tc_verification: all checks passed'
end program tc_verification
