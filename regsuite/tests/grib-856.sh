#!/bin/sh

# DESCRIPTION: GRIB-856: Wrong MARS levtype for DWD data

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=856
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.grib1

input=$my_data/arcret.1.8.tiny.grib1
grib_check_key_equals $input "levtype" "pl"


rm -f $temp
