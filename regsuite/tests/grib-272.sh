#!/bin/sh

# DESCRIPTION: GRIB-272: Wrong iDirectionIncrementInDegrees

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=272
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.grib2
input=${my_data}/sample.grib1

# The input file has iScansNegatively=1
r=`${tools_dir}/grib_get -F'%.3f' -p iDirectionIncrementInDegrees,iScansPositively $input`
[ "$r" = "1.111 0" ]

rm -f $temp
