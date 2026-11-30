#!/bin/sh

# DESCRIPTION: GRIB-328 paramId 228028 (wind gust) update required
# DISABLED: fails since MTG2

# Always source the include script
. ./include

temp1=$TMPDIR/temp.delme1.GRIB-328.grib2
temp2=$TMPDIR/temp.delme2.GRIB-328.grib2
sample2=$samples_dir/GRIB2.tmpl

# Set centre to be unknown so it is not ECMWF-specific
# We need a product defn template which includes "typeOfStatisticalProcessing"
$tools_dir/grib_set -s centre=255,productDefinitionTemplateNumber=8 $sample2 $temp1

# Set the GRIB2 spec of 228028: 10 metre wind gust in the last 3 hours
$tools_dir/grib_set -s \
discipline=0,\
parameterCategory=2,\
parameterNumber=22,\
typeOfStatisticalProcessing=2,\
lengthOfTimeRange=3,\
scaleFactorOfFirstFixedSurface=0,\
scaledValueOfFirstFixedSurface=10,\
typeOfFirstFixedSurface=103 \
$temp1 $temp2

result=`$tools_dir/grib_get -n parameter $temp2`
[ "$result" = "255 228028 10fg3 m s**-1 Maximum 10 metre wind gust in the last 3 hours" ]

# Encoding
$tools_dir/grib_set -s shortName=10fg3 $temp1 $temp2
grib_check_key_equals $temp2 "paramId,lengthOfTimeRange" "228028 3"

rm -f $temp1 $temp2

