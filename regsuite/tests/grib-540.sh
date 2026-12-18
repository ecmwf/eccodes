#!/bin/sh

# DESCRIPTION: GRIB-540: grib_api rounding/packing bug


# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=540
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

input=${my_data}/conv_snowfall.grib
temp=$TMPDIR/temp.$my_ID.grib2

${tools_dir}/grib_set -s changeDecimalPrecision=1 $input $temp
grib_check_key_equals $temp max 51.2
grib_check_key_equals $temp bitsPerValue 10

rm -f $temp
