#!/bin/sh

# DESCRIPTION: GRIB-561: DWD data no longer recognized: unknown stepType

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=561
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

input=${my_data}/data.0

res=`${tools_dir}/grib_get -wcount=1 -p stepType $input`
[ "$res" = "instant" ]

${tools_dir}/grib_ls    $input >/dev/null
${tools_dir}/grib_ls -m $input >/dev/null
