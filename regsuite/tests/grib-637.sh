#!/bin/sh

# DESCRIPTION: GRIB-637: Potential vorticity surface: incorrect decoding of "level" as double

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=637
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

input=$my_data/next.0.marsth.recent.small
grib_check_key_equals $input \
  typeOfFirstFixedSurface,scaleFactorOfFirstFixedSurface,scaledValueOfFirstFixedSurface \
  "pv 6 2"


# Get the level as a double and long
res=`$tools_dir/grib_get -F%30.30f -p level:d,level $input`
[ "$res" = "2.00000000000000000000000000000 2" ]
  
