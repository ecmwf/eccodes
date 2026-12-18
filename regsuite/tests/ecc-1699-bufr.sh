#!/bin/sh

# DESCRIPTION: ECC-1699 BUFR: Bitmap problem for ERA5 data

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1699
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/bufr_era5
${tools_dir}/bufr_dump -p $input > /dev/null

# This one used to crash
input=$my_data/crash.bufr
${tools_dir}/bufr_dump -p $input > /dev/null


# This has 61325 messages
input=$my_data/bill.bufr
${tools_dir}/bufr_set -s skipExtraKeyAttributes=1,unpack=1 $input $temp


# Clean up
rm -f $temp
