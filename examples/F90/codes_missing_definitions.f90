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
!              With the arguments "index" and an index file, the messages of the index are read:
!              there the status must not be CODES_END_OF_INDEX.
!
program codes_missing_definitions
   use eccodes
   implicit none

   integer            :: ifile, igrib, iret, status, attempts, messages, idx
   character(len=1024) :: filename, indexname

   call get_command_argument(1, filename)

   if (trim(filename) == 'index') then
      call read_index()
   else
      call read_file()
   end if

contains

   subroutine read_file()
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
   end subroutine read_file

   subroutine read_index()
      call get_command_argument(2, indexname)
      call codes_index_read(idx, trim(indexname))
      call codes_index_select(idx, 'edition', 2)

      attempts = 0
      messages = 0
      call codes_new_from_index(idx, igrib, iret)
      do while (iret /= CODES_END_OF_INDEX .and. attempts < 100)
         attempts = attempts + 1
         if (iret == CODES_SUCCESS) then
            messages = messages + 1
            call codes_release(igrib, status)
         else
            print '(a,i0)', 'status ', iret
            exit
         end if
         call codes_new_from_index(idx, igrib, iret)
      end do

      call codes_index_release(idx)
      print '(a,i0)', 'messages ', messages
   end subroutine read_index

end program codes_missing_definitions
