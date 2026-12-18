#!/bin/sh

# DESCRIPTION: ECC-756: Reduced Gaussian grids in GRIB1: count num points

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-756
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# Data came from Cy43r1: $PERM/REGRESSION_TESTING/IFS_RUNS/run_v2.1.0/:rd:lwda:g:gozk:20170301::/:0:71925:0:an:0000::::::9::
# Message number 46 has a different longitude2 => 359775
# Previously classified as global therefore numberOfDataPoints=sum(pl)=654400

grib_check_key_equals $my_data/legacy.gauss400.msg046.grib1         numberOfDataPoints,bitmapPresent,numberOfMissing '654400 0 0'
grib_check_key_equals $my_data/legacy.gauss400.msg046.withBMP.grib1 numberOfDataPoints,bitmapPresent,numberOfMissing '654400 1 21232'

grib_check_key_equals $my_data/legacy.gauss400.msg046.withBMP.CONST.grib1 numberOfDataPoints 654400

# Constant fields have no info on data section to infer the old count. So now
# we use the new algorithm and give the new count
grib_check_key_equals $my_data/legacy.gauss400.msg046.CONST.grib1         numberOfDataPoints 654392

# One coded value and a bitmap but bpv==0
grib_check_key_equals $my_data/one_coded_value_bpv0.grib1 numberOfDataPoints,bitmapPresent,numberOfMissing '5838 1 5837'

# One coded value and a bitmap and bpv==16
grib_check_key_equals $my_data/../GRIB-883/oneCodedValue.grib1 numberOfDataPoints,bitmapPresent,numberOfMissing '5838 1 5837'

rm -f $temp
