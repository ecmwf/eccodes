#!/bin/sh

# DESCRIPTION: ECC-407: codes_count should deal with unreadable files

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-407
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/EGRR20170104042011_01214215.DAT

set +e
${tools_dir}/bufr_count $input > /dev/null 2>&1
status=$?
set -e
[ $status -ne 0 ]

c=`${tools_dir}/bufr_count -f $input`
[ $c -eq 104 ]

rm -f $temp
