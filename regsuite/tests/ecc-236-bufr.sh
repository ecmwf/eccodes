#!/bin/sh

# DESCRIPTION: ECC-236: bufr_ls does not print the right value for unpacked data

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-236
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/test.temp.${my_ID}
input=$my_data/b007_31.miss.bufr

r=`${tools_dir}/bufr_get -s unpack=1 -p longStormName,stormIdentifier $input`
[ "$r" = "MISSING 17E" ]

rm -f $temp
