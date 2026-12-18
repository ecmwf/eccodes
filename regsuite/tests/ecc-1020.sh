#!/bin/sh

# DESCRIPTION: ECC-1020: codes_count hangs if input is a directory (with option -f)

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1020
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# Command should not hang so must finish within 1 second
timeout 1 ${tools_dir}/codes_count -f $samples_dir/BUFR3.tmpl  $samples_dir >/dev/null 2>&1
timeout 1 ${tools_dir}/grib_count -f  $samples_dir/GRIB2.tmpl  $samples_dir >/dev/null 2>&1

# If we pass in a single directory, then it should fail
set +e
${tools_dir}/bufr_count -f  $samples_dir >/dev/null 2>&1
status=$?
set -e
[ $status -eq 1 ]

rm -f $temp
