#!/bin/sh

# DESCRIPTION: GRIB-992: Add GRIB1 parameter '2m specific humidity' (174096)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-992
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl

${tools_dir}/grib_set -s table2Version=174,indicatorOfParameter=96 $sample1 $temp
grib_check_key_equals $temp "paramId,name" "174096 2 metre specific humidity"


rm -f $temp

