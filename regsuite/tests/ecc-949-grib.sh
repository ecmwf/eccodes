#!/bin/sh

# DESCRIPTION: ECC-949: grib_merge fails to merge grib1 tiles
# DISABLED: ECC-1848: tool deprecated

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-949
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

echo "The grib_merge tool is deprecated (ecCodes 2.37.0)"
exit 1

# Temporary directory
tempDir=$TMPDIR/temp.test.${my_ID}.dir
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

temp=temp.test.${my_ID}

input=$my_data/GRIB10852019070112.GRIB.DAT
ref=$my_ref/GRIB10852019070112.GRIB.DAT.merged
${tools_dir}/grib_merge $input $temp
${tools_dir}/grib_compare $ref $temp

input=$my_data/GRIB10852019070412.GRIB.DAT
ref=$my_ref/GRIB10852019070412.GRIB.DAT.merged
${tools_dir}/grib_merge $input $temp
${tools_dir}/grib_compare $ref $temp


# Clean up
cd
rm -fr $tempDir
