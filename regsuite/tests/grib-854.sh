#!/bin/sh

# DESCRIPTION: GRIB-854: Octahedral grids: Setting the "global" key sets invalid last longitude

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=854
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.grib
input=$my_data/octah01.grib2
grib_check_key_equals $input isOctahedral 1
grib_check_key_equals $input longitudeOfLastGridPoint 359929906

${tools_dir}/grib_set -s global=1 $input $temp
grib_check_key_equals $temp isOctahedral 1
# Some rounding takes place so new longitude is not exactly the old one
grib_check_key_equals $temp longitudeOfLastGridPoint 359929907

if [ -x ${tools_dir}/grib_check_gaussian_grid ]; then
   ${tools_dir}/grib_check_gaussian_grid $input $temp >/dev/null
fi

# Test a bad gaussian grid .e.g sub-area and broken rules!
if [ -x ${tools_dir}/grib_check_gaussian_grid ]; then
    input=$my_data/bad.gg.grib1
    set +e
    ${tools_dir}/grib_check_gaussian_grid -f $input >/dev/null 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
fi

rm -f $temp
