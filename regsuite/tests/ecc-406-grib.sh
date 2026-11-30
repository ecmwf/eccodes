#!/bin/sh

# DESCRIPTION: ECC-406: Cannot convert grid_simple to grid_second_order

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-406
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
input=$my_data/simple.bpv32.grib1

grib_check_key_equals $input edition,bitsPerValue,packingType "1 32 grid_simple"

# Convert to second order
${tools_dir}/grib_set -r -s packingType=grid_second_order $input $temp

grib_check_key_equals $temp bitsPerValue,packingType "32 grid_second_order"
${tools_dir}/grib_compare -b totalLength,section4Length,dataFlag $input $temp

size1=`wc -c < $input`
size2=`wc -c < $temp`
[ $size1 = 209876 ];
[ $size2 = 3530 ];

rm -f $temp
