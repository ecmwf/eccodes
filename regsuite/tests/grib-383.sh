#!/bin/sh

# DESCRIPTION: GRIB-383 grib_get reports negative length for large grib2 message

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-383
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
large_file=${my_data}/12_bats_glcc.grib2

res=`$tools_dir/grib_get -p totalLength $large_file`
[ "$res" = "3732480187" ]

