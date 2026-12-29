! (C) Copyright 2005- ECMWF.
!
! This software is licensed under the terms of the Apache Licence Version 2.0
! which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
!
! In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
! virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
!
!
! Description: Read the messages of a file until its end, with a status for every call.
!              Prints the status of each read which gives no message.
!              With a missing definition file this is CODES_NO_DEFINITIONS, not CODES_END_OF_FILE:
!              the program must not take it for the end of the file.
!
program codes_missing_definitions
   use eccodes
   implicit none

   integer            :: ifile, igrib, iret, status, attempts, messages
   character(len=1024) :: filename

   call get_command_argument(1, filename)
   call codes_open_file(ifile, trim(filename), 'r')

   attempts = 0
   messages = 0
   call codes_grib_new_from_file(ifile, igrib, iret)
   do while (iret /= CODES_END_OF_FILE .and. attempts < 100)
      attempts = attempts + 1
      if (iret == CODES_SUCCESS) then
         messages = messages + 1
         call codes_release(igrib, status)
      else
         print '(a,i0)', 'status ', iret
      end if
      call codes_grib_new_from_file(ifile, igrib, iret)
   end do

   call codes_close_file(ifile)
   print '(a,i0)', 'messages ', messages

end program codes_missing_definitions
