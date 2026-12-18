#!/bin/sh

# DESCRIPTION: ECC-628: BUFR local sequence for EUMETSAT AMSR-2 data

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-628
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/EUMETSAT_AMSR2.msg01.bufr
${tools_dir}/bufr_dump $input > /dev/null 2>&1


rm -f $temp
