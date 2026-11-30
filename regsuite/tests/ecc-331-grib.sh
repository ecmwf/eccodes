#!/bin/sh

# DESCRIPTION: ECC-331: grib_get_size returns incorrect size for GRIB 1 'reservedNeedNotBePresent' key

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-331
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/test.temp.${my_ID}
sample1=$samples_dir/reduced_gg_pl_320_grib1.tmpl

# Check for error on padding_grid4_1
${tools_dir}/grib_set -s deleteLocalDefinition=1 $sample1 $temp
set +e
${tools_dir}/grib_dump -O $temp | grep -q ERR
status=$?
set -e

# The grep must have failed
[ $status -ne 0 ]

rm -f $temp

