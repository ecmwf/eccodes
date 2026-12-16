! (C) Copyright 2005- ECMWF.
!
! This software is licensed under the terms of the Apache Licence Version 2.0
! which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
!
! In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
! virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
!
!
! A Fortran string has no terminating NUL: codes_get of a string key must fill a
! character variable which is exactly as long as the value, without losing its last character
!
program bufr_get_string_exact_length
  use eccodes
  implicit none
  integer            :: ibufr, iret
  character(len=12)  :: s12
  character(len=9)   :: s9
  character(len=8)   :: s8
  integer, dimension(2) :: descriptors = (/ 1011, 1015 /)

  call codes_bufr_new_from_samples(ibufr, 'BUFR4')
  call codes_set(ibufr, 'unexpandedDescriptors', descriptors)
  call codes_set(ibufr, 'shipOrMobileLandStationIdentifier', 'ABCDEFGHI') ! 9 characters
  call codes_set(ibufr, 'stationOrSiteName', 'SHORT')
  call codes_set(ibufr, 'pack', 1)
  call codes_set(ibufr, 'unpack', 1)

  ! Longer than the value: blank padded
  s12 = 'xxxxxxxxxxxx'
  call codes_get(ibufr, 'shipOrMobileLandStationIdentifier', s12, iret)
  write (*, '(a,i0,3a)') 'len=12 iret=', iret, ' [', s12, ']'
  if (iret /= CODES_SUCCESS .or. s12 /= 'ABCDEFGHI   ') stop 1

  ! Exactly as long as the value
  s9 = 'xxxxxxxxx'
  call codes_get(ibufr, 'shipOrMobileLandStationIdentifier', s9, iret)
  write (*, '(a,i0,3a)') 'len=9  iret=', iret, ' [', s9, ']'
  if (iret /= CODES_SUCCESS .or. s9 /= 'ABCDEFGHI') stop 2

  ! Shorter than the value: an error, nothing is written
  s8 = 'xxxxxxxx'
  call codes_get(ibufr, 'shipOrMobileLandStationIdentifier', s8, iret)
  write (*, '(a,i0,3a)') 'len=8  iret=', iret, ' [', s8, ']'
  if (iret == CODES_SUCCESS) stop 3

  ! A shorter value in a longer variable
  s9 = 'xxxxxxxxx'
  call codes_get(ibufr, 'stationOrSiteName', s9, iret)
  write (*, '(a,i0,3a)') 'stationOrSiteName iret=', iret, ' [', s9, ']'
  if (iret /= CODES_SUCCESS .or. s9 /= 'SHORT    ') stop 4

  call codes_release(ibufr)
end program bufr_get_string_exact_length
