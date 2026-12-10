! (C) Copyright 2005- ECMWF.
!
! This software is licensed under the terms of the Apache Licence Version 2.0
! which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
!
! In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
! virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
!
! Fortran calls on crafted messages reported by the Anthropic OSS Scanner (see codes_oss_scanner.sh).
! The arrays are too small for the values: the calls must fail with a status, not write beyond them.
!
! Usage: codes_oss_scanner MODE FILE
!   string_array  BUFR: stationOrSiteName into strings shorter than its values
!   real8_array   BUFR: year into an allocated array smaller than the number of values
!   int_array     GRIB: bitmap into an array of numberOfPoints elements (legacy grib_api interface)
!
program codes_oss_scanner
  use eccodes
  use grib_api, only: grib_open_file, grib_new_from_file, grib_get, grib_release, grib_close_file
  implicit none
  character(len=256) :: mode, filename
  integer :: ifile, msgid, iret, n, numberOfPoints
  character(len=20), dimension(:), allocatable :: names
  real(kind=8), dimension(:), allocatable :: years
  integer, dimension(:), allocatable :: bitmap

  call get_command_argument(1, mode)
  call get_command_argument(2, filename)

  select case (trim(mode))
  case ('string_array')
    call codes_open_file(ifile, filename, 'r')
    call codes_bufr_new_from_file(ifile, msgid)
    call codes_set(msgid, 'unpack', 1)
    call codes_get_size(msgid, 'stationOrSiteName', n)
    allocate (names(n))
    call codes_get_string_array(msgid, 'stationOrSiteName', names, iret)
    write (*, '(a,i0)') 'string_array status=', iret
    call codes_release(msgid)
    call codes_close_file(ifile)

  case ('real8_array')
    call codes_open_file(ifile, filename, 'r')
    call codes_bufr_new_from_file(ifile, msgid)
    call codes_set(msgid, 'unpack', 1)
    call codes_get(msgid, 'numberOfSubsets', n)
    allocate (years(n))
    call codes_get(msgid, 'year', years, iret)
    write (*, '(a,i0)') 'real8_array status=', iret
    call codes_release(msgid)
    call codes_close_file(ifile)

  case ('int_array')
    call grib_open_file(ifile, filename, 'r')
    call grib_new_from_file(ifile, msgid)
    call grib_get(msgid, 'numberOfPoints', numberOfPoints)
    allocate (bitmap(numberOfPoints))
    call grib_get(msgid, 'bitmap', bitmap, iret)
    write (*, '(a,i0)') 'int_array status=', iret
    call grib_release(msgid)
    call grib_close_file(ifile)

  case default
    write (*, '(a)') 'usage: codes_oss_scanner string_array|real8_array|int_array FILE'
    stop 1
  end select
end program codes_oss_scanner
