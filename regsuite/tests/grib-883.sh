#!/bin/sh

# DESCRIPTION: GRIB-883: Assert in g1 second order packing

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=883
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.${my_ID}

check_stats()
{
    temp_stat1=$TMPDIR/temp.${my_ID}.stat.1
    temp_stat2=$TMPDIR/temp.${my_ID}.stat.2
    f1=$1
    f2=$2
    ${tools_dir}/grib_get -F'%.3f' -p min,max,avg $f1 > $temp_stat1
    ${tools_dir}/grib_get -F'%.3f' -p min,max,avg $f2 > $temp_stat2
    diff $temp_stat1 $temp_stat2
    rm -f $temp_stat1 $temp_stat2
}

# Not enough coded values. Should stay as grid_simple
#####################################################
input=$my_data/oneCodedValue.grib1
${tools_dir}/grib_set -r -s packingType=grid_second_order $input $temp
grib_check_key_equals $temp packingType grid_simple
check_stats $input $temp

input=$my_data/twoCodedValues.grib1
${tools_dir}/grib_set -r -s packingType=grid_second_order $input $temp
grib_check_key_equals $temp packingType grid_simple
check_stats $input $temp

# Three coded values. Now we can change to 2nd order
#####################################################
input=$my_data/threeCodedValues.grib1
${tools_dir}/grib_set -r -s packingType=grid_second_order $input $temp
grib_check_key_equals $temp packingType grid_second_order
check_stats $input $temp

rm -f $temp
