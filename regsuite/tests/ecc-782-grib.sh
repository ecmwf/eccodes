#!/bin/sh

# DESCRIPTION: ECC-782: Multi-field GRIB: crash in grib_handle_new_from_file_multi

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-782
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/bad.multi.grib2
${tools_dir}/grib_ls $input >$temp 2>&1
grep -q "Invalid section number" $temp

# Clean up
rm -f $temp
