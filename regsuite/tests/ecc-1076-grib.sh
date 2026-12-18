#!/bin/sh

# DESCRIPTION: ECC-1076: Segmentation fault when reading grib1 file

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1076
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/2001140000_52.grb1
${tools_dir}/grib_ls $input 1>/dev/null 2>&1
${tools_dir}/grib_dump -O $input 1>/dev/null 2>&1


rm -f $temp
