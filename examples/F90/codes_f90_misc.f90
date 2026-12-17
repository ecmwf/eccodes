! (C) Copyright 2005- ECMWF.
!
! This software is licensed under the terms of the Apache Licence Version 2.0
! which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
!
! In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
! virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
!
!
program codes_f90_misc
   use eccodes
   implicit none

   integer :: array_of_error_codes(8), i, code, status, igrib
   character(len=64) :: error_message = ''
   real(kind=4) :: values4(2) = [1.0, 2.0]
   character(len=16), dimension(:), allocatable :: strings

   call codes_gribex_mode_on()
   call codes_gribex_mode_off()

   call codes_bufr_multi_element_constant_arrays_on()
   call codes_bufr_multi_element_constant_arrays_off()

   array_of_error_codes = [0, -2, -14, -16, -26, -28, -38, -41]
   do i = 1, size(array_of_error_codes)
      error_message = ''
      code = array_of_error_codes(i)
      call codes_get_error_string(code, error_message)
      write (*, *) 'error message: <', adjustl(trim(error_message)), '>'
   end do

   ! An invalid message id is an error, not a crash
   call codes_set(12345, 'values', values4, status)
   if (status == CODES_SUCCESS) then
      write (*, *) 'codes_set of a real(4) array with an invalid id must fail'
      stop 1
   end if

   ! An unallocated array of strings is an error: the array is not allocated by codes_get
   call codes_grib_new_from_samples(igrib, 'GRIB2')
   call codes_get_string_array(igrib, 'shortName', strings, status)
   if (status /= CODES_NULL_POINTER .or. allocated(strings)) then
      write (*, *) 'codes_get_string_array of an unallocated array must fail, status=', status
      stop 1
   end if
   call codes_release(igrib)

end program
