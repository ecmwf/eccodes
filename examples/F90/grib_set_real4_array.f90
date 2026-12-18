! (C) Copyright 2005- ECMWF.
!
! This software is licensed under the terms of the Apache Licence Version 2.0
! which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
!
! In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
! virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
!
!
! Description: Set the data values from a real(4) array, with codes_set_real4_array ('values')
!              or codes_set_force_real4_array ('codedValues'), and write the message.
!              The modes real8 and force_real8 set the same values converted to real(8).
!
! Usage: f_grib_set_real4_array <output file> <values|force|real8|force_real8>
program grib_set_real4_array_test
   use eccodes
   implicit none
   integer :: ofile, igrib, n, i
   character(len=256) :: outfile, mode
   real(kind=4), dimension(:), allocatable :: values4, back4

   call getarg(1, outfile)
   call getarg(2, mode)

   call codes_grib_new_from_samples(igrib, 'GRIB2')
   call codes_set(igrib, 'bitsPerValue', 24)
   call codes_get_size(igrib, 'values', n)
   allocate (values4(n))
   do i = 1, n
      values4(i) = 273.15 + 0.001*real(i, 4) + 1.0/3.0
   end do

   select case (trim(mode))
   case ('values')
      call codes_set_real4_array(igrib, 'values', values4)
   case ('force')
      call codes_set_force_real4_array(igrib, 'codedValues', values4)
   case ('real8')
      call codes_set_real8_array(igrib, 'values', real(values4, 8))
   case ('force_real8')
      call codes_set_force_real8_array(igrib, 'codedValues', real(values4, 8))
   case default
      write (*, *) 'unknown mode: ', trim(mode)
      stop 1
   end select

   call codes_get(igrib, 'values', back4)
   if (size(back4) /= n) then
      write (*, *) 'wrong number of values: ', size(back4), ' expected ', n
      stop 1
   end if
   if (maxval(abs(back4 - values4)) > 1.0e-3) then
      write (*, *) 'values differ: ', maxval(abs(back4 - values4))
      stop 1
   end if

   call codes_open_file(ofile, outfile, 'w')
   call codes_write(igrib, ofile)
   call codes_close_file(ofile)

   call codes_release(igrib)
   deallocate (values4, back4)

end program grib_set_real4_array_test
