#!/bin/sh

# DESCRIPTION: GRIB-968: grib_get_data fails with a GRIB containing only a single point

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-968
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.$this_test.grib

# ----------------------------------
# This should fail but not crash!
# ----------------------------------
file1=$my_data/single-point.grb
set +e
${tools_dir}/grib_get_data $file1 >/dev/null 2>&1
status=$?
set -e
[ $status -eq 240 ]


# Clean up
rm -f $temp
