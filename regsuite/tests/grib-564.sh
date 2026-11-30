#!/bin/sh

# DESCRIPTION: GRIB-564: grib_nearest returns missing values with jpeg

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=564
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

input=${my_data}/jpeg.grib2

# Really missing this time!
res=`${tools_dir}/grib_get -l 0,0 $input`
[ "$res" = "9999 9999 9999 9999 " ]

# Proper data
res=`${tools_dir}/grib_get -l 48.24,-101.267,4 $input`
[ "$res" = "50509.6 51416.8 53649.6 58347.2 " ]

res=`${tools_dir}/grib_get -l 60,60,4 $input`
[ "$res" = "68064 67713.6 68286.4 66932 " ]

res=`${tools_dir}/grib_get -l 9,25 $input`
[ "$res" = "43236 44029.6 64372 54710.4 " ]


