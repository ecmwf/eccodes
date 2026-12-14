#!/bin/sh

# DESCRIPTION: ECC-210: Segmentation fault with DWD BUFR-encoded synop data

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-210
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
input=$my_data/edzw.synop.bufr

# Before we had the local BUFR tables from DWD, we could not unpack
# The test was added to ensure it did not crash with the -f
#  ${tools_dir}/bufr_dump -f $input > $temp 2>/dev/null
#  grep -q "ERROR: unable to unpack data section" $temp

# Now we can unpack OK
${tools_dir}/bufr_dump $input  >/dev/null

# Test another file with local tables (See ECC-759)
${tools_dir}/bufr_dump $my_data/swis2-ISXD70_DWDD_281315-1807281315-DD---bin.bin >/dev/null

rm -f $temp
