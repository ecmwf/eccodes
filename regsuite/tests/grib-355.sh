#!/bin/sh

# DESCRIPTION: GRIB-355 grib_compare crashing

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=355
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.${my_ID}
out=$TMPDIR/temp.out.${my_ID}

input=${my_data}/input.grib1

${tools_dir}/grib_set -s localDefinitionNumber=14 $input $temp
${tools_dir}/grib_set -s localDefinitionNumber=13 $temp  $out
rm -f $temp

# Sanity check
grib_check_key_equals $input numberOfDirections 36
grib_check_key_equals $out   numberOfDirections 0

# We know the comparison will fail but it must NOT crash
set +e
${tools_dir}/grib_compare $input $out >/dev/null
status=$?
set -e

# Expected status should be 1. If it crashes it will be 139
[ "$status" = "1" ]

rm -f $out
