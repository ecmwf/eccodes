#!/bin/sh

# DESCRIPTION: ECC-1994: Crash: grib_compare combining -b and -r flag

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1994
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

fileA=$my_data/fileA.grib2
fileB=$my_data/fileB.grib2

blacklist="tablesVersion,numberOfDataPoints,Nside,numberOfValues,binaryScaleFactor"
${tools_dir}/grib_compare -f -b $blacklist -r $fileA $fileB


# Clean up
rm -f $temp
