#!/bin/sh

# DESCRIPTION: ECC-1012: BUFR: Key 'bufrHeaderSubCentre' should not be a codetable

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1012
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

curr_defs=`${INFO_TOOL} -d`
# Extend the definition path to include our own directory which contains
# the local element tables
export ECCODES_DEFINITION_PATH=${my_data}/definitions:${curr_defs}

input=$my_data/atovs.ypdn.2019102309.bufr
keys=`${tools_dir}/bufr_get -p localTablesVersionNumber,bufrHeaderCentre,bufrHeaderSubCentre:i,bufrHeaderSubCentre:s $input`
[ "$keys" = "2 2 214 214" ]

${tools_dir}/bufr_dump -p $input > /dev/null 2>&1


rm -f $temp
