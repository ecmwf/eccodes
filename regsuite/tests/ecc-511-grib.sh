#!/bin/sh

# DESCRIPTION: ECC-511: Invalid data read from FRET grib2 files with grid_complex_spatial_differencing packing

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-511
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/ds.mint.bin.msg01.grib2
stats=`$tools_dir/grib_get -F%.2f -p max,min,avg $input`
[ "$stats" = "299.80 254.80 280.68" ]

rm -f $temp
