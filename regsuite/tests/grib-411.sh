#!/bin/sh

# DESCRIPTION: GRIB-411 Empty GRIB: computing the average causes division by zero

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-411
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
file=${my_data}/uegabe.bw

# Computing the average (key=avg) should not result in -nan
result=`$tools_dir/grib_get -p avg,average $file`
[ "$result" = "9999 9999" ]

result=`$tools_dir/grib_get -n statistics $file`
[ "$result" = "9999 9999 9999 0 0 0 1" ]
