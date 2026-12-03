#!/bin/sh

# DESCRIPTION: ECC-1438: Iterator for subarea of reduced Gaussian grid can give different points than mir

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1438
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempText=$TMPDIR/temp.test.${my_ID}.txt
tempGrib=$TMPDIR/temp.test.${my_ID}.grib

input=$my_data/rgg_subarea.grib
${tools_dir}/grib_copy -w count=1 $input $tempGrib
grib_check_key_equals $tempGrib gridType "reduced_gg"
grib_check_key_equals $tempGrib \
  numberOfDataPoints,numberOfCodedValues,numberOfMissing,numberOfDataPointsExpected \
  '3925 3925 0 3924'


${tools_dir}/grib_get_data -F %.3f $input > $tempText

numlines=`wc -l $tempText | awk '{print $1}'`
# three messages each 3925 lines plus title
[ $numlines -eq 11778 ]

# First point
#grep -q '14.736  262.036 282.397' $temp
# Last point
#grep -q '31.173  284.975 267.028' $temp


# Check other geoiterator keys
echo 'print "[latLonValues=]";' |\
      ${tools_dir}/grib_filter - $tempGrib > $tempText
echo 'print "[distinctLatitudes=]";' |\
      ${tools_dir}/grib_filter - $tempGrib > $tempText
echo 'print "[distinctLongitudes=]";' |\
      ${tools_dir}/grib_filter - $tempGrib > $tempText


rm -f $tempText $tempGrib
