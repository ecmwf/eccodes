#!/bin/sh

# DESCRIPTION: ECC-316: GRIB1: Representation of 'seconds' unit (15) disagrees with WMO table 4 (254)
# Also GRIB-296
# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-316
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/test.temp.${my_ID}
sample1=$samples_dir/GRIB1.tmpl

input=$sample1
# Set the unit to seconds (WMO)
${tools_dir}/grib_set -s unitOfTimeRange=254,P1=78 $input $temp

# If we decode the step using seconds, it should work
result=`${tools_dir}/grib_get -s stepUnits=s -p stepUnits:s,step $temp`
[ "$result" = "s 78" ]

rm -f $temp
