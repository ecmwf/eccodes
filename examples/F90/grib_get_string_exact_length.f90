! (C) Copyright 2005- ECMWF.
!
! This software is licensed under the terms of the Apache Licence Version 2.0
! which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
!
! In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
! virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
!
!
! A Fortran string has no terminating NUL: codes_get of a string key and the name of a key
! must fill a character variable which is exactly as long as the value. A variable which is
! shorter than the value is an error: the value is not truncated.
!
program grib_get_string_exact_length
   use eccodes
   implicit none
   integer :: igrib, kiter, iret, nkeys
   character(len=64) :: long_value, name
   character(len=:), allocatable :: exact, short
   character(len=0) :: empty

   call codes_grib_new_from_samples(igrib, 'GRIB2')

   ! Keys of several accessor classes
   call check_key('gridType')
   call check_key('md5Headers')
   call check_key('validityDateTime')
   call check_key('conceptsDir2')

   ! A variable of length zero cannot hold a value
   call codes_get(igrib, 'gridType', empty, iret)
   if (iret == CODES_SUCCESS) then
      write (*, *) 'gridType: a variable of length 0 must be an error'
      stop 1
   end if

   ! The names of the keys
   nkeys = 0
   call codes_keys_iterator_new(igrib, kiter, 'ls')
   do
      call codes_keys_iterator_next(kiter, iret)
      if (iret /= CODES_SUCCESS) exit
      call codes_keys_iterator_get_name(kiter, name)
      nkeys = nkeys + 1

      allocate (character(len=len_trim(name)) :: exact)
      exact = repeat('x', len(exact))
      call codes_keys_iterator_get_name(kiter, exact, iret)
      if (iret /= CODES_SUCCESS .or. exact /= trim(name)) then
         write (*, '(3a,i0,3a)') 'name of key ', trim(name), ': iret=', iret, ' [', exact, ']'
         stop 1
      end if
      deallocate (exact)

      if (len_trim(name) > 1) then
         allocate (character(len=len_trim(name) - 1) :: short)
         call codes_keys_iterator_get_name(kiter, short, iret)
         if (iret == CODES_SUCCESS) then
            write (*, '(3a)') 'name of key ', trim(name), ': a shorter variable must be an error'
            stop 1
         end if
         deallocate (short)
      end if
   end do
   call codes_keys_iterator_delete(kiter)
   if (nkeys == 0) then
      write (*, *) 'no keys'
      stop 1
   end if

   call codes_release(igrib)

contains

   subroutine check_key(key)
      character(len=*), intent(in) :: key
      integer :: status, n

      long_value = ''
      call codes_get(igrib, key, long_value)
      n = len_trim(long_value)
      if (n < 2) then
         write (*, '(3a)') key, ': unexpected value ', trim(long_value)
         stop 1
      end if

      ! Exactly as long as the value
      allocate (character(len=n) :: exact)
      exact = repeat('x', n)
      call codes_get(igrib, key, exact, status)
      write (*, '(2a,i0,a,i0,3a)') key, ': len=', n, ' iret=', status, ' [', exact, ']'
      if (status /= CODES_SUCCESS .or. exact /= trim(long_value)) stop 1
      deallocate (exact)

      ! One character shorter than the value: an error, not a truncated value
      allocate (character(len=n - 1) :: short)
      short = repeat('x', n - 1)
      call codes_get(igrib, key, short, status)
      write (*, '(2a,i0,a,i0,3a)') key, ': len=', n - 1, ' iret=', status, ' [', short, ']'
      if (status == CODES_SUCCESS) stop 1
      deallocate (short)
   end subroutine check_key

end program grib_get_string_exact_length
