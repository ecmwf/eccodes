#!/bin/sh

# DESCRIPTION: ECC-1496: GRIB1: Nearest neighbour value incorrect for grid_second_order_constant_width

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1496
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl

input=$my_data/CLSTEMPERATURE_36.grb
res=`${tools_dir}/grib_get -l 48,17,1 $input | tr -d ' '`
[ "$res" = "272.386" ]

rm -f $temp
