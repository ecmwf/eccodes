#!/bin/sh

# DESCRIPTION: SUP-718 GRIB API bug with "grid_complex_spatial_differencing" packing

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=718
this_test=SUP-${my_ID}
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.${my_ID}.stats
ref_stats=$my_ref/PRATE.gb2.statistics
example=$my_data/PRATE.gb2

$tools_dir/grib_get -n statistics $example > $temp
diff $ref_stats $temp >/dev/null

rm -f $temp
