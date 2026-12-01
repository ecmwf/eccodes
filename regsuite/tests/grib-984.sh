#!/bin/sh

# DESCRIPTION: GRIB-984: Add GRIB2 coding for parameter 'Cloud cover' (unit=%)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-984
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl
tempSample=$TMPDIR/temp.sample.$my_ID.grib

$tools_dir/grib_set -s centre=250 $sample2 $tempSample

g2_test()
{
    pID=$1
    sample=$2
    expect=$3
    KEYS="shortName,units,name"

    $tools_dir/grib_set -s paramId=$pID $sample $temp
    k=`$tools_dir/grib_get -p $KEYS $temp`
    [ "$k" = "$expect" ]
    k=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`
    [ "$k" = "0 6 22" ]

    $tools_dir/grib_set -s discipline=0,parameterCategory=6,parameterNumber=22 $sample $temp
    grib_check_key_equals $temp "paramId" "$pID"
}
g2_wmo()
{
   paramID=$1
   result=$2

   # Test with ECMWF grib2 sample
   g2_test $paramID $sample2 "$result"

   # Test with generic grib2 sample
   g2_test $paramID $tempSample "$result"
}

#########################
# shortName   units   name
g2_wmo 260257 "ccl % Cloud cover"

$tools_dir/grib_set -s discipline=0,parameterCategory=6,parameterNumber=22 $sample2 $temp
grib_check_key_equals $temp "paramId,shortName" "260257 ccl"

rm -f $temp $tempSample
