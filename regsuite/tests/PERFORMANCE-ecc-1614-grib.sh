#!/bin/sh

# DESCRIPTION: ECC-1614: Performance: Faster grib_count and bufr_count

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1614
this_test=$my_ID
my_data=${data_dir}/GRIB-787  ## Use data from here
my_ref=${ref_dir}/${this_test}


temp=$TMPDIR/temp.test.${my_ID}

# Temporary directory
tempDir=$TMPDIR/temp.test.${my_ID}.dir
rm -rf "$tempDir"
mkdir  "$tempDir"
cd     "$tempDir"

input=$my_data/big.grib
cat $input $input $input $input > $temp

tst=$(basename $0)

# timeout will fail if command takes longer than X seconds
duration=0.1
echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/grib_count $temp >/dev/null
echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/grib_count $temp >/dev/null

# Clean up
cd
rm -fr $tempDir
