#!/bin/sh

# DESCRIPTION: ECC-551: Spectral standard deviation is shown as NAN

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-551
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
input=$my_data/div.grib2

res=`${tools_dir}/grib_get -F%g -p sd,enorm $input`
[ "$res" = "6.55553e-06 6.55553e-06" ]


rm -f $temp
