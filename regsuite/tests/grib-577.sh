#!/bin/sh

# DESCRIPTION: GRIB-577: Create GRIB1 concept for GLAMEPS CAPE parameter

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=577
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.grib
sample1=$samples_dir/GRIB1.tmpl

${tools_dir}/grib_set -s centre=enmi,table2Version=1,indicatorOfParameter=225 $sample1 $temp
grib_check_key_equals $temp shortName,paramId "cape 59"

rm -f $temp
