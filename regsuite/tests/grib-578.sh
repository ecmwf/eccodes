#!/bin/sh

# DESCRIPTION: GRIB-578: grib_compare -H for grib2

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=578
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.grib2

input=${my_data}/sample.grib2
${tools_dir}/grib_set -s scaleValuesBy=1.1 $input $temp
${tools_dir}/grib_compare -H $input $temp >/dev/null

rm -f $temp
