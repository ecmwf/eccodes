#!/bin/sh

# DESCRIPTION: ECC-782: Multi-field GRIB: crash in grib_handle_new_from_file_multi

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-782
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/bad.multi.grib2
# The invalid section may be reported with a non-zero exit status, but the tool must not crash
# (killed by SIGABRT, SIGBUS, SIGFPE, SIGKILL or SIGSEGV)
set +e
${tools_dir}/grib_ls $input >$temp 2>&1
status=$?
set -e
case $status in 134|135|136|137|139) exit 1 ;; esac
grep -q "Invalid section number" $temp

# Clean up
rm -f $temp
