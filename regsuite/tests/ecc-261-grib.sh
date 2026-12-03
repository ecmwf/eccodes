#!/bin/sh

# DESCRIPTION: ECC-261 reduce packing error (MeteoFrance contrib)
# REQUIRES: network

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-261
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempDir=$TMPDIR/temp.test.${my_ID}.dir
tempOut=temp.test.${my_ID}.txt
ref_file=$my_ref/spectral_complex.grib1.ref


# Temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

# Download input file
FILE=spectral_complex.grib1
grib_download $FILE

echo 'set decimalScaleFactor=2; print "[packedValues!1]";' | ${tools_dir}/grib_filter - $FILE > $tempOut
# diff $ref_file $tempOut >/dev/null

cd
rm -rf "$tempDir"
