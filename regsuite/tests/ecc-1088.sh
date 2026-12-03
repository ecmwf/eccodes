#!/bin/sh

# DESCRIPTION: ECC-1088: Definitions path: Core extensions added to end of path implicitly
# REQUIRES: installed

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1088
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
data_ecc1012=${data_dir}/ECC-1012

# Extend the definition path to include our own directory which contains
# the local element tables
export ECCODES_DEFINITION_PATH=${data_ecc1012}/definitions

#ECCODES_DEBUG=1 ${tools_dir}/codes_info

input=${data_ecc1012}/atovs.ypdn.2019102309.bufr
keys=`${tools_dir}/bufr_get -p localTablesVersionNumber,bufrHeaderCentre,bufrHeaderSubCentre:i,bufrHeaderSubCentre:s $input`
[ "$keys" = "2 2 214 214" ]

${tools_dir}/bufr_dump -p $input > /dev/null 2>&1


rm -f $temp
