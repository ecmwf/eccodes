#!/bin/sh

# DESCRIPTION: GRIB-787: Assertion failure: decoding large grib2 file

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=787
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

input=$my_data/big.grib
$tools_dir/grib_dump $input >/dev/null

stats=`$tools_dir/grib_get -n statistics $input`
[ "$stats" = "320.869 199.015 281.069 22.84 -1.5277 1.9873 0" ]

$tools_dir/grib_ls -l 0,0 $input >/dev/null
