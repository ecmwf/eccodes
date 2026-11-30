#!/bin/sh

# DESCRIPTION: ECC-954: GRIB: Add fire related parameters for CEMS-Fire

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-954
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
    #echo "g2_wmo $paramID ..."
    
    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    
    result=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
    [ "$result" = "2 4" ]
}

#########################
# GRIB2 representation
#########################
#      paramId "shortName units name"
g2_wmo 260540  "fwinx Numeric Forest fire weather index (as defined by the Canadian Forest Service)"
g2_wmo 260541  "ffmcode Numeric Fine fuel moisture code (as defined by the Canadian Forest Service)"
g2_wmo 260542  "dufmcode Numeric Duff moisture code (as defined by the Canadian Forest Service)"
g2_wmo 260543  "drtcode Numeric Drought code (as defined by the Canadian Forest Service)"
g2_wmo 260544  "infsinx Numeric Initial fire spread index (as defined by the Canadian Forest Service)"
g2_wmo 260545  "fbupinx Numeric Fire buildup index (as defined by the Canadian Forest Service)"
g2_wmo 260546  "fdsrte Numeric Fire daily severity rating (as defined by the Canadian Forest Service)"


rm -f $temp
