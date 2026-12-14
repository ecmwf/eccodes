#!/bin/sh

# DESCRIPTION: ECC-255: Parameters 186/187 have incorrect WMO GRIB1 codings

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-255
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl

# ECMWF Coding
# ------------
${tools_dir}/grib_set -s paramId=186 $sample1 $temp
grib_check_key_equals $temp "paramId,units,shortName,name" "186 (0 - 1) lcc Low cloud cover"

${tools_dir}/grib_set -s paramId=187 $sample1 $temp
grib_check_key_equals $temp "paramId,units,shortName,name" "187 (0 - 1) mcc Medium cloud cover"


# WMO Coding
# ------------
${tools_dir}/grib_set -s centre=0,table2Version=1,indicatorOfParameter=73 $sample1 $temp
grib_check_key_equals $temp "paramId,units,shortName,name" "3073 % lcc Low cloud cover"

${tools_dir}/grib_set -s paramId=3073 $sample1 $temp
grib_check_key_equals $temp "paramId,units,shortName,name" "3073 % lcc Low cloud cover"


${tools_dir}/grib_set -s centre=0,table2Version=1,indicatorOfParameter=74 $sample1 $temp
grib_check_key_equals $temp "paramId,units,shortName,name" "3074 % mcc Medium cloud cover"

${tools_dir}/grib_set -s paramId=3074 $sample1 $temp
grib_check_key_equals $temp "paramId,units,shortName,name" "3074 % mcc Medium cloud cover"

rm -f $temp
