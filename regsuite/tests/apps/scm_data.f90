! (C) Copyright 2005- ECMWF.
!
! This software is licensed under the terms of the Apache Licence Version 2.0
! which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
!
! In applying this licence, ECMWF does not waive the privileges and immunities
! granted to it by virtue of its status as an intergovernmental organisation
! nor does it submit to any jurisdiction.
!
! ----------------------------------------------------------------
! Repository: scm-data (https://github.com/ecmwf/scm-data)
!
! Replicates the Fortran usage of src/read_grib_scm.F90 (SUBROUTINE
! READ_GRIB_SCM), which decodes the OpenIFS/IFS output that becomes the SCM
! forcing.  src/CMakeLists.txt:32 links eccodes_f90 and the routine imports the
! legacy grib_api module (its "only" list, lines 31-39).  Call sites:
!   :127  CALL GRIB_OPEN_FILE(IFI, TRIM(FILE), 'R')
!   :128  CALL GRIB_COUNT_IN_FILE(IFI,NFIELDS)  (number of fields to expect)
!   :236  CALL GRIB_READ_FROM_FILE(IFI,IGRIBUF(IOFFSEND(I)+1:),ILEN_BYTES,IRET)
!         messages are first read into INTEGER(4) byte buffers, MPI-forwarded,
!         and decoded only on the receiving rank
!   :319  CALL GRIB_NEW_FROM_MESSAGE(IGRIB_IN,IRECBUF(NGSTA(J):NGSTA(J+1)-1),
!                                    STATUS=IRET)
!   :320  IF (IRET /= GRIB_SUCCESS) ...         (error code inspected, not fatal)
!   :327  CALL GRIB_GET(IGRIB_IN,'dataDate',idate) ; :328 'dataTime' (itime/100)
!   :330  CALL GRIB_GET(IGRIB_IN,'stepType',CSTEPTYPE)
!   :331  CALL GRIB_GET(IGRIB_IN,'stepRange',ISTEP)  (string key read as integer)
!   :332  'startStep' ; :333 'endStep'
!   :339  CALL GRIB_GET(IGRIB_IN,'bitmapPresent',ibitmap)
!   :340  IF (ibitmap == 1) CALL GRIB_GET(IGRIB_IN,'missingValue',ZINDEF)
!   :343  CALL GRIB_GET(IGRIB_IN,'typeOfGrid',CGRIDTYPE)  (reduced_gg / sh ...)
!   :344  CALL GRIB_GET(IGRIB_IN,'typeOfLevel',CLEVTYPE)
!   :345  CALL GRIB_GET(IGRIB_IN,'paramId',iparam) ; :346 'level'
!   :347  CALL GRIB_GET_SIZE(IGRIB_IN,'values',ISIZE)
!   :354/:362 CALL GRIB_GET(IGRIB_IN,'values',data(1:ISIZE))
!   :317  CALL GRIB_RELEASE(IGRIB_IN) ; :523 CALL GRIB_CLOSE_FILE(IFI)
! The input is written from the reduced_gg_pl_grib1 sample with the keys of an
! OpenIFS derive output, via GRIB_GET_MESSAGE + GRIB_WRITE_BYTES.
! Depends on: decoding a handle out of a raw message buffer rather than a file,
! the kind-agnostic scalar getters, and the 'values' array whose size has to be
! queried before the get.
! ----------------------------------------------------------------
program scm_data_f90
  use grib_api
  implicit none

  character(len=*), parameter :: infile = "temp.scm_data_f90.grib"
  integer, parameter :: nmsg = 2
  integer, parameter :: idates(nmsg) = (/ 20000115, 20000215 /)
  real(8), parameter :: ibase(nmsg) = (/ 100.0d0, 200.0d0 /)

  integer :: ifile, igrib, iret, i, nfields, nbytes, nread, isize
  integer :: idate, itime, istep, istart, iend, ibitmap, iparam, ilev
  integer(4), allocatable :: buf(:)
  real(8), allocatable :: val(:), zdata(:)
  real(8) :: zmiss, zsum
  character(len=1), pointer :: msg(:)
  character(len=64) :: csteptype, cgridtype, clevtype
  character(len=256) :: arg
  integer(8) :: fsize

  if (command_argument_count() < 1) then
     write(0,*) "usage: scm_data_f90 <data_dir>"
     stop 1
  end if
  call get_command_argument(1, arg)     ! data dir unused: input built from samples

! ---- 1. write the input: two messages, one per climatology month ----------
  do i = 1, nmsg
     call grib_new_from_samples(igrib, 'reduced_gg_pl_grib1')
     call grib_set(igrib, 'paramId', 130, status=iret) ; call chk(iret, 'set paramId')
     call grib_set(igrib, 'dataDate', idates(i), status=iret) ; call chk(iret, 'set dataDate')
     call grib_get_size(igrib, 'values', isize, status=iret) ; call chk(iret, 'size values')
     allocate(val(isize))
     val = ibase(i)
     call grib_set(igrib, 'values', val, status=iret) ; call chk(iret, 'set values')
     deallocate(val)

     call grib_get_message(igrib, msg, nbytes, status=iret) ; call chk(iret, 'get message')
     if (i == 1) then
        call grib_open_file(ifile, infile, 'W', status=iret) ; call chk(iret, 'open W')
     else
        call grib_open_file(ifile, infile, 'A', status=iret) ; call chk(iret, 'open A')
     end if
     call grib_write_bytes(ifile, msg, nbytes, status=iret) ; call chk(iret, 'write bytes')
     call grib_close_file(ifile, status=iret) ; call chk(iret, 'close out')
     call grib_release(igrib)
  end do

! ---- 2. READ_GRIB_SCM: open, count, buffer, decode, read the keys ----------
  call grib_open_file(ifile, infile, 'R', status=iret) ; call chk(iret, 'open R')
  call grib_count_in_file(ifile, nfields, status=iret) ; call chk(iret, 'count_in_file')
  if (nfields /= nmsg) then
     write(0,*) 'GRIB_COUNT_IN_FILE: expected', nmsg, 'got', nfields
     stop 1
  end if

  inquire(file=infile, size=fsize)
  allocate(buf(int((fsize + 3) / 4)))

  do i = 1, nfields
     nread = int(((fsize + 3) / 4) * 4)   ! buffer capacity, in bytes
     ! :236 the message bytes land in an integer(4) buffer, not in a handle
     call grib_read_from_file(ifile, buf, nread, status=iret) ; call chk(iret, 'read_from_file')
     if (nread <= 0) then
        write(0,*) 'GRIB_READ_FROM_FILE returned', nread, 'bytes'
        stop 1
     end if

     ! :319 decode from the (sliced) buffer, :320 the status is checked
     call grib_new_from_message(igrib, buf(1:(nread + 3) / 4), status=iret)
     if (iret /= GRIB_SUCCESS) then
        write(0,*) 'GRIB_NEW_FROM_MESSAGE failed, iret=', iret
        stop 1
     end if

     ! :327-333 the first record fixes date/time/step for the whole file
     call grib_get(igrib, 'dataDate', idate, status=iret) ; call chk(iret, 'get dataDate')
     call grib_get(igrib, 'dataTime', itime, status=iret) ; call chk(iret, 'get dataTime')
     itime = itime / 100
     call grib_get(igrib, 'stepType', csteptype, status=iret) ; call chk(iret, 'get stepType')
     call grib_get(igrib, 'stepRange', istep, status=iret) ; call chk(iret, 'get stepRange')
     call grib_get(igrib, 'startStep', istart, status=iret) ; call chk(iret, 'get startStep')
     call grib_get(igrib, 'endStep', iend, status=iret) ; call chk(iret, 'get endStep')
     if (idate /= idates(i)) then
        write(0,*) 'dataDate: expected', idates(i), 'got', idate
        stop 1
     end if
     if (itime * 100 /= 1200) then
        write(0,*) 'dataTime/100: expected 12, got', itime
        stop 1
     end if
     if (trim(csteptype) /= 'instant') then
        write(0,*) 'stepType: expected instant, got', trim(csteptype)
        stop 1
     end if
     ! stepRange is a string key: the binding returns "0-0"/"0", read as integer here
     if (istep /= istart .or. istep /= iend) then
        write(0,*) 'stepRange', istep, 'does not match startStep', istart, 'endStep', iend
        stop 1
     end if

     ! :339-340 only look for the missing value when there is a bitmap
     ibitmap = 0
     call grib_get(igrib, 'bitmapPresent', ibitmap, status=iret) ; call chk(iret, 'get bitmapPresent')
     zmiss = 0.0d0
     if (ibitmap == 1) then
        call grib_get(igrib, 'missingValue', zmiss, status=iret) ; call chk(iret, 'get missingValue')
        if (zmiss <= 0.0d0) then
           write(0,*) 'unusable missingValue', zmiss
           stop 1
        end if
     end if

     ! :343-346 the grid/level shape decides where the field is copied to
     call grib_get(igrib, 'typeOfGrid', cgridtype, status=iret) ; call chk(iret, 'get typeOfGrid')
     call grib_get(igrib, 'typeOfLevel', clevtype, status=iret) ; call chk(iret, 'get typeOfLevel')
     call grib_get(igrib, 'paramId', iparam, status=iret) ; call chk(iret, 'get paramId')
     call grib_get(igrib, 'level', ilev, status=iret) ; call chk(iret, 'get level')
     if (trim(cgridtype) /= 'reduced_gg') then
        write(0,*) 'typeOfGrid: expected reduced_gg, got', trim(cgridtype)
        stop 1
     end if
     if (trim(clevtype) /= 'isobaricInhPa') then
        write(0,*) 'typeOfLevel: expected isobaricInhPa, got', trim(clevtype)
        stop 1
     end if
     if (iparam /= 130) then
        write(0,*) 'paramId: expected 130, got', iparam
        stop 1
     end if
     if (ilev <= 0) then
        write(0,*) 'unexpected level', ilev
        stop 1
     end if

     ! :347-364 the data: size first, then the array
     call grib_get_size(igrib, 'values', isize, status=iret) ; call chk(iret, 'get size values')
     allocate(zdata(isize))
     call grib_get(igrib, 'values', zdata, status=iret) ; call chk(iret, 'get values')
     zsum = sum(zdata)
     if (abs(zsum / real(isize, 8) - ibase(i)) > 0.5d0) then
        write(0,*) 'values mean', zsum / real(isize, 8), 'expected', ibase(i)
        stop 1
     end if
     deallocate(zdata)

     call grib_release(igrib)                              ! :317
  end do

  call grib_close_file(ifile, status=iret) ; call chk(iret, 'close R')  ! :523
  deallocate(buf)

  call remove_input()
  write(0, *) 'scm_data.f90: all checks passed'
contains

  subroutine chk(iret, who)
    integer, intent(in) :: iret
    character(len=*), intent(in) :: who
    if (iret /= GRIB_SUCCESS) then
       write(0,*) who, ' failed, status=', iret
       stop 1
    end if
  end subroutine chk

  subroutine remove_input()
    integer :: u
    open(newunit=u, file=infile, status='old', action='write', iostat=iret)
    if (iret == 0) close(u, status='delete')
  end subroutine remove_input

end program scm_data_f90
