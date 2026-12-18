#!/bin/sh

# DESCRIPTION: GRIB-907: Reduced Gaussian grid: key 'global' incorrect

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=907
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$this_test

input=$my_data/msl.octa.glob.grib1

# Check 'global' key
grib_check_key_equals $input "global,isOctahedral" "1 1"

# Check numberOfDataPoints
grib_check_key_equals $input "numberOfDataPoints,numberOfCodedValues" "6599680 6599680"

# Iterator
$tools_dir/grib_get_data $input > $temp
numlines=`wc -l $temp | awk '{print $1}'`
[ "$numlines" = "6599681" ]     # 1 + numberOfDataPoints

rm -f $temp
