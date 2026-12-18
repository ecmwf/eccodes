#!/bin/sh

# DESCRIPTION: ECC-736: bufr_count -f: hangs on invalid input

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-736
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
input=$my_data/bad_len.bufr

# First check it does not hang
duration=1
timeout $duration ${tools_dir}/bufr_count -f $input

# Now check its output
count=`${tools_dir}/bufr_count -f $input`
[ $count -eq 23154 ]

rm -f $temp
