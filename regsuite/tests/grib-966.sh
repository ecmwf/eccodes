#!/bin/sh

# DESCRIPTION: GRIB-966: grib_find_nearest on single point grid

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-966
this_test=$my_ID
my_data=${data_dir}/GRIB-968 ### use another test's dir
my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.$this_test.grib

# ----------------------------------
# This should fail but not crash!
# ----------------------------------
file1=$my_data/single-point.grb
set +e
${tools_dir}/grib_ls -l 0,0 $file1 >/dev/null 2>&1
status=$?
set -e
[ $status -eq 240 ]


# Clean up
rm -f $temp
