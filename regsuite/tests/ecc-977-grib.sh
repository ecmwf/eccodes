#!/bin/sh

# DESCRIPTION: ECC-977: GRIB2 encoding of scaledValueOfEarthMinorAxis with out-of-bounds value

# Always source the include script
. ./include

my_ID=ECC-977
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.test.${my_ID}.grib
tempErr=$TMPDIR/temp.test.${my_ID}.err
sample2=$samples_dir/GRIB2.tmpl

# This key is 4 octets unsigned
KEY=scaledValueOfFirstFixedSurface
VAL_TOO_LARGE=6356752314245  # Invalid.  Bigger than 2^32
VAL_MAX_POSSIBLE=4294967295  # OK. Will end up as missing since all bits are 1
VAL_MAX_ONE_LESS=4294967294  # OK. Normal value

# Test 1
# ----------
rm -f "$tempGrib"
set +e
${tools_dir}/grib_set -s $KEY=$VAL_TOO_LARGE $sample2 $tempGrib 2>$tempErr
status=$?
set -e
[ $status != 0 ]
[ ! -f "$tempGrib" ]

grep -q "ECCODES ERROR.*the maximum allowable value is $VAL_MAX_POSSIBLE" $tempErr


# Test 2
# ----------
${tools_dir}/grib_set -s $KEY=$VAL_MAX_POSSIBLE $sample2 $tempGrib 2>$tempErr
grib_check_key_equals $tempGrib $KEY MISSING

# Test 3
# ----------
${tools_dir}/grib_set -s $KEY=$VAL_MAX_ONE_LESS $sample2 $tempGrib 2>$tempErr
grib_check_key_equals $tempGrib $KEY $VAL_MAX_ONE_LESS




rm -f $tempErr $tempGrib
