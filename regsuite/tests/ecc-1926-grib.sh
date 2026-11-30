#!/bin/sh

# DESCRIPTION: ECC-1926: GRIB2: Incorrect decoding of data for grid_complex_spatial_differencing

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1926
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

input=$my_data/dswrf-1.grib2
grib_check_key_equals $input packingType grid_complex_spatial_differencing
grib_check_key_equals $input bitsPerValue,min,max,avg,const "0 0 0 0 1"


# Clean up
rm -f $temp
