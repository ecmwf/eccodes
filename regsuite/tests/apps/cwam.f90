! (C) Copyright 2005- ECMWF.
!
! This software is licensed under the terms of the Apache Licence Version 2.0
! which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
!
! In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
! virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.

! Replicates the ecCodes usage of ECWAM (https://github.com/ecmwf/cwam):
!   ifs/fortran/yowgrib.F90 (MODULE YOWGRIB) is the wave model's GRIB layer; every
!   ecCodes call of the shipped Fortran code goes through it, with the exact syntax used here:
!     :68-70  JPGRIB_SUCCESS / JPGRIB_END_OF_FILE / JPGRIB_BUFFER_TOO_SMALL = GRIB_* constants,
!             passed through unchanged (the model branches on the numeric value)
!     :115    CALL GRIB_GET_INT(KHANDLE,CDKEY,KVAL,STATUS=IRET)
!     :159    CALL GRIB_GET_REAL8(KHANDLE,CDKEY,PVAL,STATUS=IRET)
!     :249    CALL GRIB_GET_REAL8_ARRAY(KHANDLE,CDKEY,PVAL,STATUS=IRET)  (array extent = capacity)
!     :276    CALL GRIB_SET_LONG(KHANDLE,CDKEY,KVAL,STATUS=IRET)
!     :378    CALL GRIB_SET_STRING(KHANDLE,CDKEY,CDVAL,STATUS=IRET)
!     :489    CALL GRIB_SET_REAL8_ARRAY(KHANDLE,CDKEY,PVAL,STATUS=IRET)
!     :510    CALL GRIB_OPEN_FILE(KFILE,CDPATH,CDMODE,STATUS=IRET)
!     :527    CALL GRIB_CLOSE_FILE(KFILE,STATUS=IRET)
!     :728    CALL GRIB_NEW_FROM_FILE(KFILE,KHANDLE,STATUS=IRET)   ! IRET == END_OF_FILE ends the loop
!     :751    CALL GRIB_WRITE(KHANDLE,KFILE,STATUS=IRET)
!     :792    CALL GRIB_RELEASE(KHANDLE,STATUS=IRET)
!     :861    CALL GRIB_NEW_FROM_SAMPLES(KHANDLE,TRIM(CDNAME),STATUS=IRET)
!     :881    CALL GRIB_CLONE(KHANDLE1,KHANDLE2,STATUS=IRET)
!     :903    CALL GRIB_IS_DEFINED(KHANDLE,CDKEY,IS_DEFINED,IRET)
!     :926    CALL GRIB_GET_ERROR_STRING(KRET,CLERRMSG,STATUS=IRET)
!   ifs/fortran/igrib_seams.F90:136 hardcodes GRIB_TYPE_DOUBLE = 2, GRIB_TYPE_STRING = 3
!   (from eccodes grib_api.h) for the native-type dispatch of igrib_get_value.
!   src/preset_wgrib_template.c:131 uses the sample gg_sfc_grib1 and the keys set below;
!   src/wgribencode.c:466 encodes Ni*Nj values into "values".
!
! First command-line argument: the ecCodes test data directory.

PROGRAM CWAM_TEST
    USE grib_api
    IMPLICIT NONE
    INTEGER :: KFILE, KGrib, KGrib2, KGrib3, IRET, IType, NMsg
    INTEGER :: NI, NJ, KVal
    INTEGER :: KA(1)
    REAL(8) :: PVal, Vals(32)
    REAL(8), ALLOCATABLE :: Got(:)
    CHARACTER(LEN=256) :: CDErr
    CHARACTER(LEN=*), PARAMETER :: CDPath = 'cwam_f90.grb'
    INTEGER :: IArg
    CHARACTER(LEN=512) :: CDData
    INTEGER, PARAMETER :: JTYPE_LONG = 1, JTYPE_DOUBLE = 2, JTYPE_STRING = 3   ! igrib_seams.F90:136

    CALL FAIL_UNLESS(GRIB_SUCCESS == 0, 'JPGRIB_SUCCESS (yowgrib.F90:68)')
    CALL FAIL_UNLESS(GRIB_END_OF_FILE == -1, 'JPGRIB_END_OF_FILE (yowgrib.F90:69)')
    CALL FAIL_UNLESS(GRIB_BUFFER_TOO_SMALL == -3, 'JPGRIB_BUFFER_TOO_SMALL (yowgrib.F90:70)')
    ! The module exports no GRIB_TYPE_* symbols, which is why the app hardcodes their
    ! numbers in ifs/fortran/igrib_seams.F90:136. The same constants are asserted below
    ! against what GRIB_GET_NATIVE_TYPE actually returns.
    CALL GRIB_GET_ERROR_STRING(GRIB_END_OF_FILE, CDErr, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. CDErr /= '', 'GRIB_GET_ERROR_STRING (-1)')

    IArg = COMMAND_ARGUMENT_COUNT()
    IF (IArg >= 1) THEN
        CALL GET_COMMAND_ARGUMENT(1, CDData)
    ELSE
        CDData = '.'
    END IF

    ! ---- src/preset_wgrib_template.c:131: the output template from the sample ----
    CALL GRIB_NEW_FROM_SAMPLES(KGrib, 'gg_sfc_grib1', STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_NEW_FROM_SAMPLES gg_sfc_grib1')
    CALL GRIB_GET_INT(KGrib, 'editionNumber', KVal, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. KVal == 1, 'editionNumber == 1 (preset:166)')
    CALL GRIB_GET_INT(KGrib, 'Nj', KVal, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. KVal == 96, 'Nj of the Gaussian sample')
    CALL GRIB_GET_NATIVE_TYPE(KGrib, 'gridType', IType, IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. IType == JTYPE_STRING, 'gridType is a string')
    CALL GRIB_GET_NATIVE_TYPE(KGrib, 'values', IType, IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. IType == JTYPE_DOUBLE, 'values are doubles')
    ! "step" is LONG for ecCodes but initmdl.c reads it into a REAL(JPRD) slot
    CALL GRIB_GET_NATIVE_TYPE(KGrib, 'step', IType, IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. IType == JTYPE_LONG, 'step is long')
    CALL GRIB_GET_REAL8(KGrib, 'latitudeOfFirstGridPointInDegrees', PVal, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. ABS(PVal - 88.572d0) < 1.d-6, 'sample first latitude')
    CALL GRIB_IS_DEFINED(KGrib, 'editionNumber', KVal, IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. KVal == 1, 'GRIB_IS_DEFINED true')
    CALL GRIB_IS_DEFINED(KGrib, 'thisKeyDoesNotExist', KVal, IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. KVal == 0, 'GRIB_IS_DEFINED false')

    ! ---- src/preset_wgrib_template.c: igrib_set_char/igrib_set_int on the template ----
    CALL GRIB_SET_STRING(KGrib, 'gridType', 'regular_ll', STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'set gridType (preset igrib_set_char)')
    CALL GRIB_SET_LONG(KGrib, 'Ni', 8_8, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'set Ni')
    CALL GRIB_SET_LONG(KGrib, 'Nj', 4_8, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'set Nj')
    CALL GRIB_SET_REAL8(KGrib, 'latitudeOfFirstGridPointInDegrees', 90.d0, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'set latitudeOfFirstGridPointInDegrees')
    CALL GRIB_SET_REAL8(KGrib, 'longitudeOfFirstGridPointInDegrees', 0.d0, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'set longitudeOfFirstGridPointInDegrees')
    CALL GRIB_SET_REAL8(KGrib, 'jDirectionIncrementInDegrees', 20.d0, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'set jDirectionIncrementInDegrees')
    CALL GRIB_SET_REAL8(KGrib, 'iDirectionIncrementInDegrees', 45.d0, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'set iDirectionIncrementInDegrees')
    CALL GRIB_SET_LONG(KGrib, 'bitsPerValue', 12_8, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'set bitsPerValue (yowgribhd 16/9 bits)')

    ! ---- src/wgribencode.c:466: igrib_set_real8_array(h,"values",...) with Ni*Nj points ----
    NI = 8; NJ = 4
    DO KVal = 1, NI * NJ
        Vals(KVal) = 0.5d0 + 0.25d0 * DBLE(KVal - 1)
    END DO
    CALL GRIB_SET_REAL8_ARRAY(KGrib, 'values', Vals, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'set values array')
    CALL GRIB_GET_INT(KGrib, 'Ni', KVal, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. KVal == 8, 'Ni read back')
    CALL GRIB_GET_INT(KGrib, 'Nj', KVal, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. KVal == 4, 'Nj read back')

    ! ---- igrib_write / igrib_new_from_file: write two fields, read the run back ----
    CALL GRIB_OPEN_FILE(KFILE, TRIM(CDPath), 'w', STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_OPEN_FILE w')
    CALL GRIB_WRITE(KGrib, KFILE, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_WRITE')
    CALL GRIB_WRITE(KGrib, KFILE, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_WRITE second message')
    CALL GRIB_CLOSE_FILE(KFILE, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_CLOSE_FILE')

    CALL GRIB_OPEN_FILE(KFILE, TRIM(CDPath), 'r', STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_OPEN_FILE r')
    NMsg = 0
    DO
        CALL GRIB_NEW_FROM_FILE(KFILE, KGrib2, STATUS=IRET)
        IF (IRET == GRIB_END_OF_FILE) EXIT
        CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_NEW_FROM_FILE')
        NMsg = NMsg + 1
        ! src/readpre.c:644 / grib2wgrid.c:1267 decode with an Ni*Nj sized buffer
        ALLOCATE(Got(NI * NJ))
        CALL GRIB_GET_REAL8_ARRAY(KGrib2, 'values', Got, STATUS=IRET)
        CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_GET_REAL8_ARRAY values')
        CALL FAIL_UNLESS(ABS(Got(1) - 0.5d0) < 0.01d0, 'first decoded value')
        CALL FAIL_UNLESS(ABS(Got(NI * NJ) - 8.25d0) < 0.01d0, 'last decoded value')
        DEALLOCATE(Got)
        CALL GRIB_GET_REAL8(KGrib2, 'step', PVal, STATUS=IRET)
        CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. PVal == 0.d0, 'step read as real8')
        ! igrib_clone: the model keeps a copy of the template handle
        CALL GRIB_CLONE(KGrib2, KGrib3, STATUS=IRET)
        CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_CLONE')
        CALL GRIB_GET_INT(KGrib3, 'Nj', KVal, STATUS=IRET)
        CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. KVal == 4, 'the clone sees the same grid')
        CALL GRIB_RELEASE(KGrib3, STATUS=IRET)
        CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_RELEASE clone')
        CALL GRIB_RELEASE(KGrib2, STATUS=IRET)
        CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_RELEASE')
    END DO
    CALL GRIB_CLOSE_FILE(KFILE, STATUS=IRET)
    CALL FAIL_UNLESS(NMsg == 2, 'two messages read back, then GRIB_END_OF_FILE')
    CALL GRIB_RELEASE(KGrib, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_RELEASE template')

    ! ---- a real GRIB1 file of the test data, read the way the model reads its input ----
    CALL GRIB_OPEN_FILE(KFILE, TRIM(CDData)//'/lfpw.grib1', 'r', STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_OPEN_FILE data file')
    CALL GRIB_NEW_FROM_FILE(KFILE, KGrib, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS, 'GRIB_NEW_FROM_FILE data file')
    CALL GRIB_GET_INT(KGrib, 'paramId', KVal, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. KVal == 129, 'paramId of the first field')
    CALL GRIB_GET_INT(KGrib, 'Ni', KVal, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. KVal == 240, 'Ni of the data file')
    CALL GRIB_GET_INT(KGrib, 'Nj', KVal, STATUS=IRET)
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. KVal == 121, 'Nj of the data file')
    CALL GRIB_GET_INT_ARRAY(KGrib, 'Ni', KA, STATUS=IRET)   ! the seam reads ints through an array too
    CALL FAIL_UNLESS(IRET == GRIB_SUCCESS .AND. KA(1) == 240, 'GRIB_GET_INT_ARRAY')
    CALL GRIB_RELEASE(KGrib, STATUS=IRET)
    CALL GRIB_CLOSE_FILE(KFILE, STATUS=IRET)

    ! the model removes its output file when the run is over (the C test does the same)
    OPEN(UNIT=97, FILE=TRIM(CDPath), STATUS='OLD', ACTION='WRITE', IOSTAT=IRET)
    IF (IRET == 0) CLOSE(UNIT=97, STATUS='DELETE')

    WRITE(0, *) 'cwam.f90: ok'

CONTAINS

    SUBROUTINE FAIL_UNLESS(LCOND, CDWHAT)
        LOGICAL, INTENT(IN) :: LCOND
        CHARACTER(LEN=*), INTENT(IN) :: CDWHAT
        CHARACTER(LEN=256) :: CDErr
        INTEGER :: KLast
        IF (.NOT. LCOND) THEN
            KLast = IRET
            CDErr = ''                       ! yowgrib.F90:924 clears the buffer first
            CALL GRIB_GET_ERROR_STRING(KLast, CDErr, STATUS=IRET)
            WRITE(0, *) 'CWAM TEST FAILED: ', TRIM(CDWHAT), ' status=', KLast, ' ', TRIM(CDErr)
            STOP 1
        END IF
    END SUBROUTINE FAIL_UNLESS

END PROGRAM CWAM_TEST
