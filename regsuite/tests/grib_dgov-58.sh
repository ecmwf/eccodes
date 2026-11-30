#!/bin/sh

# DESCRIPTION: DGOV-58: Parameters CAPE and CAPES in the last 6 hours
# DISABLED: fails since MTG2

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=DGOV-58
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$this_test.grib

latest=$($tools_dir/grib_get -p tablesVersionLatest $sample2)
tempSample=$TMPDIR/temp.sample.$this_test.tmpl
${tools_dir}/grib_set -s tablesVersion=$latest $sample2 $tempSample

KEYS="discipline,shortName,units,name"

g2_wmo()
{
   paramID=$1
   shortName=$2
   units=$3
   name=$4

   # Ensure we do not use the ECMWF local codes. Change centre
   $tools_dir/grib_set -s stepType=max,centre=255,paramId=$paramID $tempSample $temp #2>/dev/null

   result=`$tools_dir/grib_get -p $KEYS $temp`
   # Also check discipline is not 192 (local coding)
   [ "$result" = "0 $shortName $units $name" ]
   
   grib_check_key_equals $temp parameterCategory 7
   grib_check_key_equals $temp lengthOfTimeRange 6
   grib_check_key_equals $temp typeOfStatisticalProcessing 2
}

###### paramId shortName units        name #############
g2_wmo 228035  "mxcape6"  "J kg**-1"    "Maximum CAPE in the last 6 hours"
g2_wmo 228036  "mxcapes6" "m**2 s**-2"  "Maximum CAPES in the last 6 hours"

rm -f $temp $tempSample
