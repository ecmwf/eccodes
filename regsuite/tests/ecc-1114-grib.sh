#!/bin/sh

# DESCRIPTION: ECC-1114: Lat/Lon iterator: Support the Mercator grid

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1114
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
input=$my_data/mercator.t.grib2
grib_check_key_equals $input gridType "mercator"

${tools_dir}/grib_get_data -F %.3f $input > $temp
numlines=`wc -l $temp | awk '{print $1}'`
[ $numlines -eq 2465 ]
# First point
grep -q '14.736  262.036 282.397' $temp
# Last point
grep -q '31.173  284.975 267.028' $temp

# Check other geoiterator keys
echo 'print "[latLonValues] [distinctLatitudes] [distinctLongitudes]";' |\
      ${tools_dir}/grib_filter - $input > $temp


rm -f $temp
