#!/bin/sh

# DESCRIPTION: GRIB-203 grib_ls -l fails with 2nd order packed and boustrophedonic ordering

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=203
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

input=$my_data/mono_grib_2.bin
grib_check_key_equals $input "edition,packingType" "1 grid_second_order"

res=`${tools_dir}/grib_get -l 36,30,1 $input`
[ "$res" = "299.896  " ]
