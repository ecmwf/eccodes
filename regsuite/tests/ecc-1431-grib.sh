#!/bin/sh

# DESCRIPTION: ECC-1431: GRIB2: CCSDS encoding failure AEC_STREAM_ERROR

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1431
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

input=$my_data/simple_random_million.grib
${tools_dir}/grib_set -r -s packingType=grid_ccsds $input $temp

grib_check_key_equals $temp packingType grid_ccsds
minmax=`${tools_dir}/grib_get -F%.4f -pmin,max $temp`
[ "$minmax" = "0.0001 0.0010" ]

${tools_dir}/grib_compare -c data:n $input $temp


rm -f $temp
