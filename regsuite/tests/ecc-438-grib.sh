#!/bin/sh

# DESCRIPTION: ECC-438: stepUnits throws errors when processing GRIBs with stepUnit != 1 (hour)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-438
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

input=$my_data/COSMODE_ASWDIR_S_2016120712_vv_75.tiny.grb2
grib_check_key_equals $input centre,indicatorOfUnitOfTimeRange "edzw 0"
${tools_dir}/grib_ls                 $input > /dev/null   # plain
${tools_dir}/grib_ls -s stepUnits=0  $input > /dev/null   # 0 == minutes
${tools_dir}/grib_ls -s stepUnits=13 $input > /dev/null   # 13 == seconds

result=$( ${tools_dir}/grib_get -p stepRange $input )
[ "$result" = "0-75" -o "$result" = "0m-75m" ]

# grib_check_key_equals $input stepRange "0-75"
grib_check_key_equals $input stepUnits:s "m"


rm -f $temp
