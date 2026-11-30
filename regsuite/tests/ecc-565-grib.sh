#!/bin/sh

# DESCRIPTION: ECC-565: grib_merge issues with Canadian GRIB1 GTS products
# DISABLED: ECC-1848: tool deprecated

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-565
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

# Temporary directory
tempDir=$TMPDIR/temp.test.${my_ID}.dir
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

temp=temp.test.${my_ID}

input=$my_data/mfr.GRIB10852017102500.GRIB.DAT
ref=$my_ref/mfr.GRIB10852017102500.GRIB.REF

${tools_dir}/grib_merge $input $temp
${tools_dir}/grib_compare $ref $temp

# Clean up
cd
rm -fr $tempDir
