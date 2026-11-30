#!/bin/sh

# DESCRIPTION: ECC-990: Valgrind: grib_copy -r on packingType of grid_second_order_general_grib1
# REQUIRES: valgrind network

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-990
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempDir=$TMPDIR/temp.test.${my_ID}.dir
# Create temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

input=gen.grib
URL=https://sites.ecmwf.int/repository/eccodes/test-data/data/$input
wget --tries=1 --timeout=10 -nv -q -O $input $URL

valgrind -q --error-exitcode=1 ${tools_dir}/grib_copy -r $input $temp

# Clean up ------------------------
cd
rm -rf "$tempDir"
rm -f $temp

