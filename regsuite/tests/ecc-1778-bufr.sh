#!/bin/sh

# DESCRIPTION: ECC-1778: Crash: Decoding invalid BUFR file

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1778
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/EGRR20240104091000_07790382.DAT.bufr_ls_segfault

set +e
${tools_dir}/bufr_ls $input > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ] # There are some unreadable messages

grep -q "1850 of 1862 total messages in 1 files" $temp

${tools_dir}/bufr_count -f $input > $temp 2>&1
grep -q "1850" $temp

# Clean up
rm -f $temp
