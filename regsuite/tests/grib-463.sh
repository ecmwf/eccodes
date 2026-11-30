#!/bin/sh

# DESCRIPTION: GRIB-463: Problem identifying "2d" (dewpoint temp)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-463
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB1.tmpl
sampleTemp=$TMPDIR/GRIB1.temp.463.tmpl
temp=$TMPDIR/temp.463.grib2

# Change centre so we don't pick up ECMWF local coding
$tools_dir/grib_set -s centre=84 $sample $sampleTemp


testp()
{
   t2v=$1
   expected="168 2d 2 metre dewpoint temperature"
   $tools_dir/grib_set -s \
     table2Version=3,indicatorOfParameter=17,indicatorOfTypeOfLevel=105,level=2 \
     $sampleTemp $temp
     
   result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
   [ "$result" = "$expected" ]
}

# Test with different table2Version values (all WMO)
testp 1
testp 2
testp 3


# Test by setting the paramId to 168
$tools_dir/grib_set -s paramId=168 $sampleTemp $temp
result=`$tools_dir/grib_get -p table2Version,indicatorOfParameter $temp`
[ "$result" = "3 17" ]

# Now test the shortName
$tools_dir/grib_set -s shortName=2d $sampleTemp $temp
result=`$tools_dir/grib_get -p table2Version,indicatorOfParameter $temp`
[ "$result" = "3 17" ]


# Clean up
rm -f $temp $sampleTemp
