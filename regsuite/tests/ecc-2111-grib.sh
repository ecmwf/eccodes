#!/bin/sh

# DESCRIPTION: ECC-2111: GRIB1: Changing packingType of grid_second_order_constant_width to grid_simple fails

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-2111
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl

input=$my_data/grid_second_order_constant_width.grib1
grib_check_key_equals $input "edition,packingType" "1 grid_second_order_constant_width"
${tools_dir}/grib_set -r -s packingType=grid_simple $input $temp
grib_check_key_equals $temp "edition,packingType,bitsPerValue" "1 grid_simple 12"

stat1=$( ${tools_dir}/grib_get -p min,max,avg $input )
stat2=$( ${tools_dir}/grib_get -p min,max,avg $temp )
[ "$stat1" = "$stat2" ]


# Clean up
rm -f $temp
