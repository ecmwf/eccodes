#!/bin/sh

# DESCRIPTION: ECC-1274: BUFR: duplicated/incorrect error messages during decode

# Always source the include script
. ./include
set -u

# Point to where the data and the reference files are to be found
my_ID=ECC-1274
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempOut=$TMPDIR/temp.test.${my_ID}.err
tempRef=$TMPDIR/temp.test.${my_ID}.ref

input=$my_data/B011B122.msg07.bufr

set +e
${tools_dir}/bufr_dump -p $input 2>$tempOut
status=$?
set -e
[ $status -ne 0 ]

grep -q "unable to get descriptor 063000" $tempOut
grep -q "unable to get descriptor 063255" $tempOut

# Clean up
rm -f $tempRef $tempOut
