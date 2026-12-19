! (C) Copyright 2005- ECMWF.
!
! This software is licensed under the terms of the Apache Licence Version 2.0
! which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
!
! In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
! virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
!
! ----------------------------------------------------------------
! Application: pproc-legacy (https://github.com/ecmwf/pproc-legacy)
! Fortran post-processing (extseasplot) using the legacy grib_api module.
! Replicated call sites (paths relative to the repo root):
!   extseasplot/seasplotmm/getfield.f90
!     103  CALL grib_open_file(IFFILE,CLFCFILE,'r')
!     127  CALL grib_new_from_file(IFFILE,IGRIB,IRET)
!     128  IF(IRET.EQ.GRIB_END_OF_FILE) EXIT FORESCAN
!     133  IF(IRET.NE.GRIB_SUCCESS) -> abort            (error-code handling)
!     144  CALL grib_get(IGRIB,'localDefinitionNumber',ILOCALDEF)  ! app requires 16
!     153-156 'indicatorOfParameter','table2Version','indicatorOfTypeOfLevel','level'
!     166-171 'type','stream','class','centre','systemNumber','methodNumber' read as INTEGER
!     197-200 'day','month','year' + 'expver' read as STRING (4 chars, left justified)
!     228    'perturbationNumber'
!     251-265 'numberOfPoints', 'gridType' string prefix compared with
!             "regular_ll"/"regular_gg"/"reduced_gg", then 'Ni','Nj' and, for
!             reduced_gg, the 'pl' array (allocated from Nj)
!     274-277 latitude/longitudeOfFirst/LastGridPointInDegrees
!     292-298 consistency check of 'gridType'/'numberOfPoints' between fields
!     305-306 CALL grib_set(IGRIB,'missingValue',RMISS) then grib_get 'values'
!             ("we use grib_get instead of grib_get_data for efficiency")
!     326,332 CALL GRIB_RELEASE / GRIB_CLOSE_FILE
!   extseasplot/extpostproc/lat_ave.f90  88-99: grib_new_from_file,
!     grib_get_size(gribid,'values',n), grib_get 'indicatorOfParameter','level','values'
!   extseasplot/extpostproc/bsiso.f90    29-68: numberOfPointsAlongAParallel/
!     Meridian, lat/lon first+last, indicatorOfParameter, get_size 'values',
!     'values', and the computed statistics 'min','max','average'
!   extseasplot/interpw/interpw.f90      104-272: open input 'r' and output 'w',
!     scan until GRIB_END_OF_FILE, grib_set 'missingValue', grib_get_size 'values',
!     grib_get 'values','numberOfMissing','bitmapPresent','gridType','Ny','Nx',
!     'numberOfParallelsBetweenAPoleAndTheEquator','pl','jScansPositively',
!     grib_set 'values' + new regular_ll grid (gridType,Nx,Ny,lat/lon first+last,
!     ijDirectionIncrementGiven,iScansNegatively,i/jDirectionIncrementInDegrees),
!     then CALL grib_write(igrib,NOUNIT)
!   extseasplot/extverif/score.f90       51-61: same read loop over several files
!   extseasplot/climagram/plot_climag_gribapi.f90 485-585: do while (kret /=
!     GRIB_END_OF_FILE), 'dataDate','month','year','numberOfDataPoints'
! Depends on: the legacy grib_api Fortran module (grib_get/grib_set generic
!   interfaces typing keys by the argument kind), GRIB_END_OF_FILE/GRIB_SUCCESS
!   constants, grib_new_from_file status argument, string vs integer access to
!   the ECMWF local-definition keys, 'pl' array access, statistics keys, and the
!   read-modify-write path of interpw.
! The seasonal monthly-mean keys 'forecastMonth','verifyingMonth' and
!   localDefinitionNumber=16 are only present on SEASON4 system16 products
!   (shipped as 'vars.*' text stubs in the repo, no GRIB sample available in the
!   ecCodes data dir), so they are exercised only through the localDefinitionNumber
!   read of getfield.f90 line 144.
! Input is created here from the ecCodes samples GRIB1.tmpl (ECMWF GRIB1,
!   regular_ll), reduced_gg_pl_grib1.tmpl and regular_ll_sfc_grib1.tmpl, with the
!   keys the applications set. Runs with cwd = scratch, data dir as argv(1).
! ----------------------------------------------------------------
program pproc_legacy
  use grib_api
  implicit none

  integer(kind=kindOfInt) :: iunit, iunit_out
  integer(kind=kindOfInt) :: igrib
  integer :: iret
  integer :: nfield
  integer :: ilocaldef, iparam, itable, iflag
  integer :: ilevel, iyear, imonth, iday, iens, idate
  integer :: itype_i, istream_i, iclass_i, icentre_i
  integer :: nmiss, ibitmap
  integer :: ni, nj, npts, npts_prev, nsize
  integer :: nx_out, ny_out, nlon2, nlat2
  real    :: rlat1, rlon1, rlat2, rlon2, rmiss
  real    :: rmin, rmax, ravrg
  real    :: flat2, flon2, dlon2, dlat2
  real, allocatable :: psec4(:), values_out(:)
  integer, allocatable :: pl(:)
  character(len=128) :: datadir, cgrid, cexpver, cgrid_prev
  logical :: lredgg

  ! The harness passes the ecCodes data directory. It is not needed here: the
  ! input is built from the samples (ECCODES_SAMPLES_PATH) with the keys the
  ! apps set, and everything runs in the scratch cwd.
  call getarg(1, datadir)
  if (len_trim(datadir) == 0) then
    print *, 'usage: pproc_legacy <data_dir>'
    stop 1
  end if

  ! ------------------------------------------------------------------
  ! 0. Build the file the applications open (getfield.f90 line 103
  !    'grib_open_file(IFFILE,CLFCFILE,"r")').  Created from the ecCodes
  !    samples with the keys the apps set/read, in a fixed field order.
  ! ------------------------------------------------------------------
  call grib_open_file(iunit_out, 'indata', 'w')

  ! seasonal monthly mean style field: ECMWF GRIB1, regular_ll 360x181
  call grib_new_from_samples(igrib, 'GRIB1')
  call grib_set(igrib, 'level', 500)
  call grib_set(igrib, 'indicatorOfParameter', 129)
  call grib_set(igrib, 'dataDate', 20070301)   ! getfield: "Initial day is not 1st of month"
  call grib_write(igrib, iunit_out)
  call grib_release(igrib)

  ! reduced_gg field: getfield.f90 lines 261-265 read Nj and the 'pl' array
  call grib_new_from_samples(igrib, 'reduced_gg_pl_grib1')
  call grib_set(igrib, 'dataDate', 20070301)
  call grib_write(igrib, iunit_out)
  call grib_release(igrib)

  ! third field: same gridType as the first but a different size, so that the
  ! consistency guards of getfield.f90 lines 292-299 can be exercised
  call grib_new_from_samples(igrib, 'regular_ll_sfc_grib1')
  call grib_set(igrib, 'dataDate', 20070301)
  call grib_write(igrib, iunit_out)
  call grib_release(igrib)

  call grib_close_file(iunit_out)

  ! ------------------------------------------------------------------
  ! 1. getfield.f90 scan loop (lines 125-332) and the statistics reads of
  !    bsiso.f90 lines 34-68 / lat_ave.f90 lines 88-99
  ! ------------------------------------------------------------------
  call grib_open_file(iunit, 'indata', 'r')
  nfield = 0
  npts_prev = -1
  cgrid_prev = 'none'
  rmiss = -999.9

  FORESCAN: do
    call grib_new_from_file(iunit, igrib, iret)
    ! getfield.f90 line 128: end of file is a status, not an error
    if (iret .eq. GRIB_END_OF_FILE) exit FORESCAN
    ! getfield.f90 line 133: any other non-zero status is fatal
    if (iret .ne. GRIB_SUCCESS) then
      print *, 'FAIL grib_new_from_file status', iret
      stop 1
    end if
    nfield = nfield + 1

    ! getfield.f90 line 144: localDefinitionNumber decides whether the field
    ! is a seasonal monthly mean (the app demands 16 and rejects the rest)
    call grib_get(igrib, 'localDefinitionNumber', ilocaldef)
    if (ilocaldef .ne. 1) then
      print *, 'FAIL localDefinitionNumber', ilocaldef
      stop 1
    end if

    ! getfield.f90 lines 153-156: field selection keys (the app compares them
    ! with KPAR/KTABLE/KPLEVEL to decide whether the field is wanted)
    call grib_get(igrib, 'indicatorOfParameter', iparam)
    call grib_get(igrib, 'table2Version', itable)
    call grib_get(igrib, 'indicatorOfTypeOfLevel', iflag)
    call grib_get(igrib, 'level', ilevel)
    if (itable .ne. 128) then
      print *, 'FAIL table2Version', itable
      stop 1
    end if
    if (iparam .ne. param_expected(nfield) .or. ilevel .ne. level_expected(nfield)) then
      print *, 'FAIL parameter/level of field', nfield, iparam, ilevel
      stop 1
    end if
    ! getfield.f90 line 160: pressure-level fields are the only ones with
    ! indicatorOfTypeOfLevel 100 that the level check applies to
    if (iflag .ne. merge(100, 1, nfield .ne. 3)) then
      print *, 'FAIL indicatorOfTypeOfLevel of field', nfield, iflag
      stop 1
    end if

    ! getfield.f90 lines 197-200, 228: date keys, expver as a left-justified
    ! 4-character string, ensemble member number
    call grib_get(igrib, 'year', iyear)
    call grib_get(igrib, 'month', imonth)
    call grib_get(igrib, 'day', iday)
    if (iyear .ne. 2007 .or. imonth .ne. 3 .or. iday .ne. 1) then
      print *, 'FAIL year/month/day', iyear, imonth, iday
      stop 1
    end if
    ! plot_climag_gribapi.f90 line 507 reads 'dataDate' into an integer
    call grib_get(igrib, 'dataDate', idate)
    if (idate .ne. 20070301) then
      print *, 'FAIL dataDate', idate
      stop 1
    end if
    cexpver = ' '
    call grib_get(igrib, 'expver', cexpver)
    if (cexpver(1:4) .ne. '0001') then
      print *, 'FAIL expver [', cexpver, ']'
      stop 1
    end if

    ! getfield.f90 lines 166-171: the ECMWF local-definition keys are read
    ! into integers; centre/type/stream/class must come back as coded values
    call grib_get(igrib, 'type', itype_i)
    call grib_get(igrib, 'stream', istream_i)
    call grib_get(igrib, 'class', iclass_i)
    call grib_get(igrib, 'centre', icentre_i)
    if (itype_i .ne. 2 .or. istream_i .ne. 1025 .or. &
        iclass_i .ne. 1 .or. icentre_i .ne. 98) then
      print *, 'FAIL type/stream/class/centre', itype_i, istream_i, iclass_i, icentre_i
      stop 1
    end if

    if (nfield .eq. 1) then
      ! getfield.f90 line 228: perturbationNumber indexes the ensemble member
      call grib_get(igrib, 'perturbationNumber', iens)
      if (iens .ne. 0) then
        print *, 'FAIL perturbationNumber', iens
        stop 1
      end if
    end if

    ! getfield.f90 lines 251-253: numberOfPoints and gridType drive the
    ! allocation; the gridType string is compared by its first 10 characters
    call grib_get(igrib, 'numberOfPoints', npts)
    cgrid = ' '
    call grib_get(igrib, 'gridType', cgrid)
    lredgg = cgrid(1:10) .eq. 'reduced_gg'
    if (lredgg) then
      ! getfield.f90 lines 261-265: only Nj exists, 'pl' is allocated from Nj
      call grib_get(igrib, 'Nj', nj)
      if (npts .ne. 6114 .or. nj .ne. 64) then
        print *, 'FAIL reduced_gg Nj/numberOfPoints', nj, npts
        stop 1
      end if
      if (allocated(pl)) deallocate(pl)
      allocate(pl(nj))
      pl = 0
      call grib_get(igrib, 'pl', pl)
      ! the app loops over the parallels using pl: the point counts must add up
      if (sum(pl) .ne. npts) then
        print *, 'FAIL sum(pl)', sum(pl), 'numberOfPoints', npts
        stop 1
      end if
      if (pl(1) .ne. pl(nj) .or. minval(pl) .le. 0) then
        print *, 'FAIL pl extremes', pl(1), pl(nj), minval(pl)
        stop 1
      end if
    else
      ! getfield.f90 lines 254-260: regular grids give Ni and Nj
      call grib_get(igrib, 'Ni', ni)
      call grib_get(igrib, 'Nj', nj)
      if (ni * nj .ne. npts) then
        print *, 'FAIL Ni*Nj', ni, nj, 'numberOfPoints', npts
        stop 1
      end if
    end if

    ! getfield.f90 lines 274-277: grid extremes, read as reals.  The three
    ! samples have different latitudinal coverage (90, 87.864 and 60 degrees).
    call grib_get(igrib, 'latitudeOfFirstGridPointInDegrees', rlat1)
    call grib_get(igrib, 'longitudeOfFirstGridPointInDegrees', rlon1)
    call grib_get(igrib, 'latitudeOfLastGridPointInDegrees', rlat2)
    call grib_get(igrib, 'longitudeOfLastGridPointInDegrees', rlon2)
    if (nfield .eq. 1) then
      if (rlat1 .ne. 90.0 .or. rlon1 .ne. 0.0 .or. rlat2 .ne. -90.0) then
        print *, 'FAIL global grid extremes', rlat1, rlon1, rlat2
        stop 1
      end if
    else if (nfield .eq. 2) then
      if (abs(rlat1 - 87.864) .gt. 0.01 .or. abs(rlat2 + 87.864) .gt. 0.01) then
        print *, 'FAIL reduced_gg grid extremes', rlat1, rlat2
        stop 1
      end if
    else
      if (rlat1 .ne. 60.0 .or. rlat2 .ne. 0.0 .or. rlon1 .ne. 0.0) then
        print *, 'FAIL field 3 grid extremes', rlat1, rlon1, rlat2
        stop 1
      end if
    end if

    ! getfield.f90 lines 292-299: the app aborts when the gridType string or
    ! the numberOfPoints of a later field differ from the first one.  The
    ! three fields of 'indata' are deliberately inconsistent, so the guards
    ! must trigger exactly as the app expects.
    if (nfield .eq. 2) then
      if (cgrid .eq. cgrid_prev) then
        print *, 'FAIL reduced_gg field has gridType', cgrid
        stop 1
      end if
      if (npts .eq. npts_prev) then
        print *, 'FAIL field 2 has the size of field 1', npts
        stop 1
      end if
    else if (nfield .eq. 3) then
      ! same gridType as field 1 (getfield.f90 line 292 passes) but a
      ! different numberOfPoints (line 297 is the guard that fires)
      if (cgrid .ne. 'regular_ll') then
        print *, 'FAIL field 3 gridType', cgrid
        stop 1
      end if
      if (npts .eq. npts_prev) then
        print *, 'FAIL field 3 has the size of field 2', npts
        stop 1
      end if
    end if
    cgrid_prev = cgrid
    npts_prev = npts

    ! bsiso.f90 lines 34-44: the lat/lon indexing of the plot uses the number
    ! of points along a parallel and along a meridian
    if (.not. lredgg) then
      call grib_get(igrib, 'numberOfPointsAlongAParallel', nx_out)
      call grib_get(igrib, 'numberOfPointsAlongAMeridian', ny_out)
      if (nx_out .ne. ni .or. ny_out .ne. nj) then
        print *, 'FAIL points along parallel/meridian', nx_out, ny_out, ni, nj
        stop 1
      end if
    end if

    ! lat_ave.f90 line 89 / bsiso.f90 line 59 / interpw.f90 line 137:
    ! grib_get_size on 'values' sizes the array before grib_get
    call grib_get_size(igrib, 'values', nsize)
    if (nsize .ne. npts) then
      print *, 'FAIL get_size values', nsize, 'numberOfPoints', npts
      stop 1
    end if
    if (allocated(psec4)) deallocate(psec4)
    allocate(psec4(nsize))

    ! getfield.f90 lines 305-306: the missing value is set before the values
    ! are read ("we use grib_get instead of grib_get_data")
    call grib_set(igrib, 'missingValue', rmiss)
    psec4 = 0.0
    call grib_get(igrib, 'values', psec4)

    ! bsiso.f90 lines 66-68: the masking of the plot relies on the decoded
    ! min/max/average of the field
    call grib_get(igrib, 'min', rmin)
    call grib_get(igrib, 'max', rmax)
    call grib_get(igrib, 'average', ravrg)
    if (nfield .eq. 1) then
      ! GRIB1.tmpl is a constant geopotential field: min == max == average
      if (abs(rmax - rmin) .gt. 1.0e-6) then
        print *, 'FAIL min/max of a constant field', rmin, rmax
        stop 1
      end if
      if (abs(ravrg - rmin) .gt. 1.0e-3 .or. rmin .lt. 47000.0 .or. rmin .gt. 48000.0) then
        print *, 'FAIL average/min of constant field', ravrg, rmin
        stop 1
      end if
      if (abs(psec4(1) - rmin) .gt. 1.0e-3 .or. abs(psec4(nsize) - rmin) .gt. 1.0e-3) then
        print *, 'FAIL values vs min', psec4(1), psec4(nsize), rmin
        stop 1
      end if
    end if

    ! getfield.f90 line 326: every field is released before the next read
    call grib_release(igrib)
  enddo FORESCAN
  ! getfield.f90 line 128: the scan must end on GRIB_END_OF_FILE
  if (iret .ne. GRIB_END_OF_FILE) then
    print *, 'FAIL scan did not end on GRIB_END_OF_FILE', iret
    stop 1
  end if
  if (nfield .ne. 3) then
    print *, 'FAIL number of fields read', nfield
    stop 1
  end if
  ! getfield.f90 line 332 / score.f90 line 61
  call grib_close_file(iunit)

  ! ------------------------------------------------------------------
  ! 2. interpw.f90 read-modify-write path (lines 104-272): a field is read,
  !    interpolated onto a coarser regular_ll grid with grib_set and written
  !    to the output file with grib_write.
  ! ------------------------------------------------------------------
  call grib_open_file(iunit, 'indata', 'r')
  call grib_open_file(iunit_out, 'outdata', 'w')

  iret = GRIB_SUCCESS
  nfield = 0
  FILESCAN: do
    call grib_new_from_file(iunit, igrib, iret)
    ! interpw.f90 lines 126-132: the same two statuses, tested in this order
    if (iret .eq. GRIB_END_OF_FILE) then
      exit FILESCAN
    else if (iret .ne. GRIB_SUCCESS) then
      print *, 'FAIL interpw grib_new_from_file status', iret
      stop 1
    end if
    nfield = nfield + 1

    ! interpw.f90 lines 135-158
    call grib_set(igrib, 'missingValue', rmiss)
    call grib_get_size(igrib, 'values', nsize)
    if (allocated(psec4)) deallocate(psec4)
    allocate(psec4(nsize))
    psec4 = 0.0
    call grib_get(igrib, 'values', psec4)
    call grib_get(igrib, 'numberOfMissing', nmiss)
    call grib_get(igrib, 'bitmapPresent', ibitmap)
    if (nmiss .ne. 0 .or. ibitmap .ne. 0) then
      print *, 'FAIL numberOfMissing/bitmapPresent', nmiss, ibitmap
      stop 1
    end if

    ! interpw.f90 lines 161-171: input grid.  Nx is read unconditionally and
    ! replaced by pl(N) for reduced_gg, N being the number of parallels between
    ! a pole and the equator
    cgrid = ' '
    call grib_get(igrib, 'gridType', cgrid)
    call grib_get(igrib, 'Ny', ny_out)
    call grib_get(igrib, 'Nx', nx_out)
    if (cgrid(1:11) .eq. 'reduced_gg') then
      call grib_get(igrib, 'numberOfParallelsBetweenAPoleAndTheEquator', iflag)
      if (allocated(pl)) deallocate(pl)
      allocate(pl(ny_out))
      pl = 0
      call grib_get(igrib, 'pl', pl)
      nx_out = pl(iflag)
      ! interpw.f90 lines 185-190: scanning direction of a gaussian grid
      call grib_get(igrib, 'jScansPositively', ibitmap)
      if (ibitmap .ne. 0) then
        print *, 'FAIL jScansPositively', ibitmap
        stop 1
      end if
      if (iflag .ne. 32 .or. nx_out .le. 0) then
        print *, 'FAIL reduced_gg pl(N)/N', nx_out, iflag
        stop 1
      end if
      ! for a reduced grid the number of stored values is sum(pl), not Nx*Ny
      ! (interpw.f90 allocates values(NX*NY) for the expanded grid)
      if (sum(pl) .ne. nsize) then
        print *, 'FAIL reduced_gg sum(pl) vs values', sum(pl), nsize
        stop 1
      end if
    else
      if (nx_out * ny_out .ne. nsize) then
        print *, 'FAIL Nx/Ny vs size of values', nx_out, ny_out, nsize
        stop 1
      end if
    end if

    ! output grid: 8 x 5 regular_ll; the interpolated values go in the app's
    ! values_out array (interpw.f90 lines 246-257)
    nlon2 = 8
    nlat2 = 5
    flat2 = 80.0
    flon2 = 0.0
    dlon2 = 45.0
    dlat2 = 40.0
    if (allocated(values_out)) deallocate(values_out)
    allocate(values_out(nlon2 * nlat2))
    values_out = 1.5
    call grib_set(igrib, 'values', values_out)
    ! interpw.f90 lines 259-270: the grid description is rewritten completely
    call grib_set(igrib, 'gridType', 'regular_ll')
    call grib_set(igrib, 'Nx', nlon2)
    call grib_set(igrib, 'Ny', nlat2)
    call grib_set(igrib, 'latitudeOfFirstGridPointInDegrees', flat2)
    call grib_set(igrib, 'longitudeOfFirstGridPointInDegrees', flon2)
    call grib_set(igrib, 'ijDirectionIncrementGiven', 1)
    call grib_set(igrib, 'latitudeOfLastGridPointInDegrees', -flat2)
    call grib_set(igrib, 'longitudeOfLastGridPointInDegrees', &
                  flon2 + real(nlon2 - 1) * dlon2)
    call grib_set(igrib, 'iDirectionIncrementInDegrees', dlon2)
    call grib_set(igrib, 'jDirectionIncrementInDegrees', dlat2)
    call grib_set(igrib, 'iScansNegatively', 0)

    ! interpw.f90 line 272
    call grib_write(igrib, iunit_out)
    call grib_release(igrib)
  enddo FILESCAN
  call grib_close_file(iunit)
  call grib_close_file(iunit_out)

  ! ------------------------------------------------------------------
  ! 3. the file written by grib_write is read back the way the downstream
  !    extseasplot programs open their input (score.f90 lines 51-61)
  ! ------------------------------------------------------------------
  call grib_open_file(iunit, 'outdata', 'r')
  nfield = 0
  do
    call grib_new_from_file(iunit, igrib, iret)
    if (iret .eq. GRIB_END_OF_FILE) exit
    if (iret .ne. GRIB_SUCCESS) then
      print *, 'FAIL outdata grib_new_from_file status', iret
      stop 1
    end if
    nfield = nfield + 1

    ! the output grid of interpw.f90 lines 259-270 must come back intact
    cgrid = ' '
    call grib_get(igrib, 'gridType', cgrid)
    if (cgrid(1:10) .ne. 'regular_ll') then
      print *, 'FAIL outdata gridType', cgrid
      stop 1
    end if
    call grib_get(igrib, 'numberOfDataPoints', npts)
    call grib_get_size(igrib, 'values', nsize)
    if (npts .ne. 40 .or. nsize .ne. 40) then
      print *, 'FAIL outdata size', npts, nsize
      stop 1
    end if
    call grib_get(igrib, 'Nx', nx_out)
    call grib_get(igrib, 'Ny', ny_out)
    if (nx_out .ne. 8 .or. ny_out .ne. 5) then
      print *, 'FAIL outdata Nx/Ny', nx_out, ny_out
      stop 1
    end if
    call grib_get(igrib, 'latitudeOfFirstGridPointInDegrees', rlat1)
    call grib_get(igrib, 'latitudeOfLastGridPointInDegrees', rlat2)
    call grib_get(igrib, 'iDirectionIncrementInDegrees', rlon2)
    if (rlat1 .ne. 80.0 .or. rlat2 .ne. -80.0 .or. rlon2 .ne. 45.0) then
      print *, 'FAIL outdata grid extremes', rlat1, rlat2, rlon2
      stop 1
    end if

    ! the values set by interpw.f90 line 257 survive write and re-decode
    if (allocated(psec4)) deallocate(psec4)
    allocate(psec4(nsize))
    psec4 = 0.0
    call grib_get(igrib, 'values', psec4)
    if (maxval(abs(psec4 - 1.5)) .gt. 1.0e-4) then
      print *, 'FAIL outdata values round trip', minval(psec4), maxval(psec4)
      stop 1
    end if

    ! the other headers of the field are untouched by the grid rewrite
    call grib_get(igrib, 'level', ilevel)
    if (ilevel .ne. level_expected(nfield)) then
      print *, 'FAIL outdata level', nfield, ilevel
      stop 1
    end if
    call grib_release(igrib)
  end do
  call grib_close_file(iunit)
  if (nfield .ne. 3) then
    print *, 'FAIL outdata fields', nfield
    stop 1
  end if

  ! remove the files of the test
  open(newunit=iunit, file='indata', status='old')
  close(iunit, status='delete')
  open(newunit=iunit, file='outdata', status='old')
  close(iunit, status='delete')

  if (allocated(psec4)) deallocate(psec4)
  if (allocated(pl)) deallocate(pl)
  if (allocated(values_out)) deallocate(values_out)

contains

  ! indicatorOfParameter of the three fields written to 'indata' in section 0
  integer function param_expected(n)
    integer, intent(in) :: n
    select case (n)
      case (1)
        param_expected = 129
      case (2)
        param_expected = 130
      case default
        param_expected = 167
    end select
  end function param_expected

  ! level of the three fields written to 'indata' in section 0
  integer function level_expected(n)
    integer, intent(in) :: n
    select case (n)
      case (1)
        level_expected = 500
      case (2)
        level_expected = 1000
      case default
        level_expected = 0
    end select
  end function level_expected

end program pproc_legacy
