#!/bin/sh

# DESCRIPTION: ECC-976: More user-friendly error when key cannot be decoded as double or long

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-976
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# Test 1: GRIB string as double(DISABLED)
# ------------------------------
#set +e
#${tools_dir}/grib_get -p identifier:d $samples_dir/GRIB1.tmpl 2>$temp
#status=$?
#set -e
#grep -q 'Cannot unpack identifier as double' $temp
#grep -q 'Hint: Try unpacking as string'      $temp


# Test 2: GRIB concept as long (DISABLED)
# -----------------------------------------
#set +e
#${tools_dir}/grib_get -p units:i $samples_dir/GRIB2.tmpl 2>$temp
#status=$?
#set -e
#grep -q 'Cannot unpack units as long'   $temp
#grep -q 'Hint: Try unpacking as string' $temp


# Test 3: BUFR string as integer
# ------------------------------
set +e
${tools_dir}/bufr_get -p section1Padding:i $samples_dir/BUFR3.tmpl >$temp 2>&1
status=$?
set -e
#cat $temp
grep -q "Passed array is too small" $temp
#grep -q 'Cannot unpack section1Padding as long' $temp
#grep -q 'Hint: Try unpacking as bytes'          $temp

rm -f $temp
