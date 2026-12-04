#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

. ./include.ctest.sh

# Regression tests for crafted messages reported by the Anthropic OSS Scanner.
# Each case builds a small invalid message and checks that the tools report an error
# (or decode it safely) instead of reading or writing outside their buffers.

label="codes_oss_scanner_test"
tempIn=temp.$label.in
tempOut=temp.$label.out
tempText=temp.$label.txt
tempFilt=temp.$label.filt

# A process killed by a signal exits with 128+signal (e.g. 134 SIGABRT, 139 SIGSEGV).
# The tools exit with the (negative) ecCodes error code, i.e. 160 or more
is_crash()
{
    [ $1 -gt 128 ] && [ $1 -lt 160 ]
}

# Run a command which must fail with an error, not crash
# Usage: expect_error "message" command args...
expect_error()
{
    _msg=$1
    shift
    set +e
    "$@" > $tempText 2>&1
    _status=$?
    set -e
    if [ $_status -eq 0 ] || is_crash $_status; then
        echo "Expected an error (not a crash) from: $*  (status=$_status)"
        cat $tempText
        exit 1
    fi
    grep -q "$_msg" $tempText
}

# Run a command which must not crash (it may or may not report an error)
# Usage: expect_no_crash command args...
expect_no_crash()
{
    set +e
    "$@" > $tempText 2>&1
    _status=$?
    set -e
    if is_crash $_status; then
        echo "Crash in: $*  (status=$_status)"
        cat $tempText
        exit 1
    fi
}


# ANT-2026-41R5P5SN: expandedOriginalCodes of an empty expansion
# --------------------------------------------------------------
printf 'BUFR\000\0003\004\000\000\026\000\000b\000\000\000\000\001\000\000\034\000\007\344\001\001\000\000\000\000\000\011\000\000\001\200\207\000\000\000\010\000\000\000\000\0007' > $tempIn
printf '777' >> $tempIn
result=$(${tools_dir}/bufr_get -p expandedOriginalCodes:s $tempIn)
[ "$result" = "" ]

# ANT-2026-4G14JYL1: GRIB1 second-order general packing with more groups than the secondary bitmap
# ------------------------------------------------------------------------------------------------
printf 'GRIB\000\000h\001\000\000\034\001b\000\377\200\202d\000\000\000\007\031\000\000\000\000\000\000\000\000\000\025\000\000\000\000\000 \000\377\000\000@\000\001\000\000' > $tempIn
printf '\000\000\000\000\200\000\000\000\000\366\030\003\350\003\350\000\000\000\000\000\000\000 P\000\000\000\000\000\000\000\000\0000\000\000\000\003\000@\000\000\000\000\340\000\000\000' >> $tempIn
printf '\000\000\000\0007777GRIB\000\000h\001\000\000\034\001b\000\377\200\202d\000\000\000\007\031\000\000\000\000\000\000\000\000\000\025\000\000\000\000\000 \000' >> $tempIn
printf '\377\000\000@\000\001\000\000\000\000\000\000\200\000\000\000\000\366\030\003\350\003\350\000\000\000\000\000\000\000 P\000\000\000\000\000\000\000\000\0000\000\000\000\003\000@' >> $tempIn
printf '\000\000\000\000\370\000\000\000\000\000\000\0007777' >> $tempIn
expect_error "Secondary bitmap is inconsistent" ${tools_dir}/grib_get_data $tempIn

# ANT-2026-54ZT8DHB: nearest neighbours on a short constant width second-order field
# ----------------------------------------------------------------------------------
printf 'GRIB\000\000\240\001\000\000\034\200b\001\377\200\202d\001\364\030\001\001\000\000\001\000\000\000\000\000\000\025\000\000\000\000\000 \000\377\000\000\036\000\002\000\003' > $tempIn
printf '\350\000\000\000\200\000\000\000\000qH\003\350\003\350\000\000\000\000\000\000\000X@\000\000\000\000\000\000\000\000\000 \000\000\000\001\000:\000\010\200\000\000\000\000\000' >> $tempIn
printf '\000\000\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013\013' >> $tempIn
printf '\013\013\013\013\013\013\013\013\013\013\013\0137777' >> $tempIn
expect_error "Invalid argument" ${tools_dir}/grib_get -l 0.5,27.5 $tempIn

# ANT-2026-8SINOAC1: halfByte of a GRIB1 message ending after the section 4 length
# --------------------------------------------------------------------------------
printf 'GRIB\000\000\047\001\000\000\034\000\000\000\377\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\0007777' > $tempIn
expect_error "over message boundary" ${tools_dir}/grib_get -p halfByte $tempIn

# ANT-2026-6X8USQX5: grib_dump -j of a bitmap with fewer coded values than set bits
# ---------------------------------------------------------------------------------
printf 'GRIB\000\000\000\002\000\000\000\000\000\000\000\323\000\000\000\025\001\000b\000\000\004\000\001\007\327\003\027\014\000\000\000\002\000\000\000H\003\000\000\000\000\036\000' > $tempIn
printf '\000\000\000\006\377\377\377\377\377\377\377\377\377\377\377\377\377\377\377\000\000\000\006\000\000\000\005\000\000\000\000\377\377\377\377\003\223\207\000\000\000\000\0000\000\000\000\000' >> $tempIn
printf '\001\311\303\200\000[\215\200\000\344\341\300\000\000\000\000\042\004\000\000\000\000\000\000\000\377\200\000\000\000\001\000\000\000\000\001\377\377\377\377\377\377\377\377\377\377\377\000' >> $tempIn
printf '\000\000\025\005\000\000\000\034\000\000?\200\000\000\000\000\000\000\010\000\000\000\000\012\006\000\377\377\377\374\000\000\000!\007\001\002\003\004\005\006\007\010\011\012\013\014\015' >> $tempIn
printf '\016\017\020\021\022\023\024\025\026\027\030\031\032\033\0347777' >> $tempIn
expect_no_crash ${tools_dir}/grib_dump -j $tempIn
grep -q "does not match bitmap" $tempText

# Clean up
rm -f $tempIn $tempOut $tempText $tempFilt
