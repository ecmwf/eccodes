! (C) Copyright 2005- ECMWF.
!
! This software is licensed under the terms of the Apache Licence Version 2.0
! which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
!
! In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
! virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
!
!
! Description: The data values as real(4) arrays, for every packing type.
!              Setting real(4) values gives the message of the same values as real(8),
!              and the values read as real(4) are the values read as real(8).
!              This must hold with and without ECCODES_SINGLE_PRECISION=1.
!
! Usage: f_grib_single_precision_packing            messages of all packing types, created from the samples
!        f_grib_single_precision_packing file...    the messages of the files (reading only)
!
program grib_single_precision_packing
   use eccodes
   implicit none

   character(len=40), parameter :: grid_grib2(15) = [character(len=40) :: &
      'grid_simple', 'grid_simple_matrix', 'grid_complex', 'grid_complex_spatial_differencing', &
      'grid_ieee', 'grid_jpeg', 'grid_png', 'grid_ccsds', 'grid_simple_log_preprocessing', &
      'grid_second_order', 'grid_second_order_boustrophedonic', 'grid_second_order_no_boustrophedonic', &
      'grid_second_order_row_by_row', 'grid_second_order_constant_width', 'grid_second_order_general_grib1']
   character(len=40), parameter :: grid_grib1(10) = [character(len=40) :: &
      'grid_simple', 'grid_simple_matrix', 'grid_ieee', 'grid_jpeg', &
      'grid_second_order', 'grid_second_order_boustrophedonic', 'grid_second_order_no_boustrophedonic', &
      'grid_second_order_row_by_row', 'grid_second_order_constant_width', 'grid_second_order_general_grib1']
   character(len=40), parameter :: spectral(3) = [character(len=40) :: &
      'spectral_simple', 'spectral_complex', 'spectral_ieee']
   real(kind=8), parameter :: missing = 9999.0d0
   character(len=40), parameter :: bifourier(1) = [character(len=40) :: 'bifourier_complex']

   integer :: nargs, i, ifile, igrib, iret, nmessages, tested, failures
   character(len=1024) :: path
   character(len=64) :: packingType

   tested = 0
   failures = 0
   nargs = command_argument_count()

   if (nargs == 0) then
      call check_packing_types('regular_ll_sfc_grib2', grid_grib2, .true.)
      call check_packing_types('regular_ll_sfc_grib1', grid_grib1, .true.)
      call check_packing_types('sh_ml_grib2', spectral, .false.)
      call check_packing_types('sh_ml_grib1', spectral, .false.)
      call check_packing_types('lambert_bf_grib2', bifourier, .false.)
   else
      do i = 1, nargs
         call get_command_argument(i, path)
         call codes_open_file(ifile, trim(path), 'r')
         nmessages = 0
         do
            call codes_grib_new_from_file(ifile, igrib, iret)
            if (iret /= CODES_SUCCESS) exit
            nmessages = nmessages + 1
            packingType = 'unknown'
            call codes_get(igrib, 'packingType', packingType, iret)
            write (path(len_trim(path) + 1:), '(a,i0)') ' message ', nmessages
            call check_get(igrib, trim(path)//' '//trim(packingType))
            path = path(1:index(path, ' message ') - 1)
            call codes_release(igrib)
         end do
         call codes_close_file(ifile)
      end do
   end if

   write (*, '(i0,a,i0,a)') tested, ' messages, ', failures, ' failures'
   if (failures > 0 .or. tested == 0) stop 1

contains

   ! Messages of the sample with the packing types, with and without a bitmap
   subroutine check_packing_types(sample, packing_types, with_bitmap)
      character(len=*), intent(in) :: sample
      character(len=*), intent(in) :: packing_types(:)
      logical, intent(in) :: with_bitmap
      integer :: k, bitmap, last_bitmap

      last_bitmap = 0
      if (with_bitmap) last_bitmap = 1
      do k = 1, size(packing_types)
         do bitmap = 0, last_bitmap
            call check_set_and_get(sample, trim(packing_types(k)), bitmap)
         end do
      end do
   end subroutine check_packing_types

   subroutine check_set_and_get(sample, packing_type, bitmap)
      character(len=*), intent(in) :: sample, packing_type
      integer, intent(in) :: bitmap
      integer :: h4, h8, status, n, j, size4, size8
      real(kind=4), dimension(:), allocatable :: values4
      character(len=1), dimension(:), allocatable :: message4, message8
      character(len=128) :: label

      write (label, '(4a,i0)') sample, ' ', packing_type, ' bitmap=', bitmap

      ! Two messages, created in the same way
      call new_message(sample, packing_type, bitmap, h8, n, status)
      if (status == CODES_FUNCTIONALITY_NOT_ENABLED) then
         write (*, '(2a)') trim(label), ': skipped, the packing type is not enabled'
         return
      end if
      if (status /= CODES_SUCCESS) then
         call failed(label, 'cannot set the packingType', status)
         return
      end if
      call new_message(sample, packing_type, bitmap, h4, n, status)

      allocate (values4(n))
      do j = 1, n
         values4(j) = 250.0 + 20.0*sin(real(j, 4)/37.0) + 5.0*cos(real(j, 4)/11.0) + 0.001*real(mod(j, 97), 4)
      end do
      if (bitmap == 1) then
         do j = 1, n, 13
            values4(j) = real(missing, 4)
         end do
      end if

      ! The same values as real(8) and as real(4) give the same message
      call codes_set(h8, 'values', real(values4, 8), status)
      if (status /= CODES_SUCCESS) then
         call failed(label, 'cannot set the real(8) values', status)
      else
         call codes_set(h4, 'values', values4, status)
         if (status /= CODES_SUCCESS) then
            call failed(label, 'cannot set the real(4) values', status)
         else
            call codes_get_message_size(h8, size8)
            call codes_get_message_size(h4, size4)
            allocate (message8(size8), message4(size4))
            call codes_copy_message(h8, message8)
            call codes_copy_message(h4, message4)
            if (size4 /= size8) then
               call failed(label, 'the message of the real(4) values has another size', size4 - size8)
            else if (any(message4 /= message8)) then
               call failed(label, 'the message of the real(4) values differs', count(message4 /= message8))
            end if
            call check_get(h4, label)
         end if
      end if

      call codes_release(h4)
      call codes_release(h8)
   end subroutine check_set_and_get

   ! A message of the sample with the packing type, for n values
   subroutine new_message(sample, packing_type, bitmap, h, n, status)
      character(len=*), intent(in) :: sample, packing_type
      integer, intent(in) :: bitmap
      integer, intent(out) :: h, n, status

      call codes_grib_new_from_samples(h, sample)
      call codes_set(h, 'packingType', packing_type, status)
      if (status /= CODES_SUCCESS) then
         call codes_release(h)
         return
      end if
      call codes_get_size(h, 'values', n)
      if (bitmap == 1) then
         call codes_set(h, 'missingValue', missing)
         call codes_set(h, 'bitmapPresent', 1)
      end if
   end subroutine new_message

   ! The values read as real(4) are the values read as real(8), up to the rounding of real(4)
   subroutine check_get(h, label)
      integer, intent(in) :: h
      character(len=*), intent(in) :: label
      integer :: status, j, ndiff
      real(kind=4), dimension(:), allocatable :: values4
      real(kind=8), dimension(:), allocatable :: values8
      real(kind=4) :: expected

      call codes_get(h, 'values', values8, status)
      if (status == CODES_FUNCTIONALITY_NOT_ENABLED) then
         write (*, '(2a)') trim(label), ': skipped, the packing type is not enabled'
         return
      end if
      tested = tested + 1
      if (status /= CODES_SUCCESS) then
         call failed(label, 'cannot get the real(8) values', status)
         return
      end if
      call codes_get(h, 'values', values4, status)
      if (status /= CODES_SUCCESS) then
         call failed(label, 'cannot get the real(4) values', status)
         return
      end if
      if (size(values4) /= size(values8)) then
         call failed(label, 'another number of real(4) values', size(values4) - size(values8))
         return
      end if
      ndiff = 0
      do j = 1, size(values8)
         expected = real(values8(j), 4)
         if (abs(values4(j) - expected) > 2*spacing(expected)) ndiff = ndiff + 1
      end do
      if (ndiff > 0) then
         call failed(label, 'real(4) values differ from the real(8) values', ndiff)
         return
      end if
      write (*, '(2a,i0,a)') trim(label), ': ', size(values8), ' values'
   end subroutine check_get

   subroutine failed(label, what, number)
      character(len=*), intent(in) :: label, what
      integer, intent(in) :: number

      failures = failures + 1
      write (*, '(4a,i0,a)') trim(label), ': ERROR: ', what, ' (', number, ')'
   end subroutine failed

end program grib_single_precision_packing
