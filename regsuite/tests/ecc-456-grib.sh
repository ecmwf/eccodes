#!/bin/sh

# DESCRIPTION: ECC-456: type=oi for UERRA data

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-456
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# This data is from Sweden (centre=eswi)
input_an=$my_data/an.hirlam.grib2
input_oi=$my_data/oi.hirlam.grib2

grib_check_key_equals $input_an mars.type an
grib_check_key_equals $input_oi mars.type oi

rm -f $temp
