#!/bin/sh

# DESCRIPTION: GRIB-553: Units of top net radiation

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=553
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.$my_ID.grib2
sample1=$samples_dir/GRIB2.tmpl
sample2=$samples_dir/sh_ml_grib2.tmpl

${tools_dir}/grib_set -s stepType=accum,paramId=150 $sample1 $tempGrib
grib_check_key_equals $tempGrib units "J m**-2"

${tools_dir}/grib_set -s stepType=accum,paramId=150 $sample2 $tempGrib
grib_check_key_equals $tempGrib units "J m**-2"

rm -f $tempGrib
