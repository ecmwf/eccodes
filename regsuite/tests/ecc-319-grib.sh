#!/bin/sh

# DESCRIPTION: ECC-319: GRIBEditionNumber returns '?' if queried as a string

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-319
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/test.temp.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

grib_check_key_equals $sample1 "GRIBEditionNumber:s" "1"
grib_check_key_equals $sample2 "GRIBEditionNumber:s" "2"

#rm -f $temp
