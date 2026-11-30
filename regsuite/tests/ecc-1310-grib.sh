#!/bin/sh

# DESCRIPTION: ECC-1310: GRIB2: add convective specific rain/snow water content

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1310
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,units,name"

g2_wmo()
{
    paramID=$1
    expected=$2
    
    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s stepType=accum,centre=255,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    result=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
    [ "$result" = "0 1" ]
}

#      paramId 'shortName units name'
g2_wmo 260292  'crwc_conv kg kg**-1 Specific rain water content (convective)'
g2_wmo 260293  'cswc_conv kg kg**-1 Specific snow water content (convective)'


rm -f $temp
