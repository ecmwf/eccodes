#!/bin/sh

# DESCRIPTION: GRIB reduced gaussian grids
# REQUIRES: numdiff network

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=grib_reduced_gaussian
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=temp.test.${my_ID}
tempRef=temp.ref.${my_ID}
tempDir=$TMPDIR/temp.test.${my_ID}.dir

# Use temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

# Download input files
FILE1=reduced_gaussian_sub_area.grib1
grib_download $FILE1
FILE2=reduced_gaussian_sub_area.grib2
grib_download $FILE2

# Both should generate the same output
REFERENCE=$my_ref/reduced_gaussian_sub_area.ref

# Fix any negative longitudes in reference
cat $REFERENCE | sed 1d | awk '{if ($2<0) $2+=360; print $0}' > $tempRef

# Fix longitudes > 360
${tools_dir}/grib_get_data $FILE1 | sed 1d | awk '{if($2>=360) $2-=360; print $0}' > $temp
numdiff $tempRef $temp >/dev/null

${tools_dir}/grib_get_data $FILE2 | sed 1d | awk '{if($2>=360) $2-=360; print $0}' > $temp
numdiff $tempRef $temp >/dev/null

#########
cd
rm -rf "$tempDir"
