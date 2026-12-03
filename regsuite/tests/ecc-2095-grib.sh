#!/bin/sh

# DESCRIPTION: ECC-2095: GRIB: Complex-packed fields with a 0 group reference are treated as constant

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-2095
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

input=$my_data/region_subset.grib
grib_check_key_equals $input packingType,bitsPerValue 'grid_complex 0'
#$tools_dir/grib_ls -jn statistics $input

stats=$( ${tools_dir}/grib_get -F%.1f -p max,min,avg $input )
[ "$stats" = '280.7 277.8 279.5' ]

grib_check_key_equals $input bitsPerValue,const "0 0"
