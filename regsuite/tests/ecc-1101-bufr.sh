#!/bin/sh

# DESCRIPTION: ECC-1101: BUFR decoding: error message issued if numberOfSubsets==0 and empty data section

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1101
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

export ECCODES_FAIL_IF_LOG_MESSAGE=1
input=$my_data/empty_data_section.bufr

ns=`${tools_dir}/bufr_get -p numberOfSubsets $input`
[ $ns -eq 0 ]
${tools_dir}/bufr_dump -p $input >/dev/null


rm -f $temp
