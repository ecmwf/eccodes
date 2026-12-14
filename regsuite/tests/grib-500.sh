#!/bin/sh

# DESCRIPTION: GRIB-500 grib_ls -i out of bounds

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=500
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$my_ID.grib

# Should FAIL: -ve value
set +e
$tools_dir/grib_ls -i -1 $sample 2>/dev/null 1>&2
status=$?
set -e
[ $status -eq 1 ]

# Should FAIL. Valid range = 0 -> 65159
set +e
$tools_dir/grib_ls -i 65160 $sample  2>/dev/null 1>&2
status=$?
set -e
[ $status -eq 1 ]

# Proper case. Beware of trailing spaces in output!
res=`$tools_dir/grib_get -i 0 $sample`
[ "$res" = "47485.4  " ]

# Clean up
rm -f $temp
