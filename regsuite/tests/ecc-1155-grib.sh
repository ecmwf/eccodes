#!/bin/sh

# DESCRIPTION: ECC-1155: GRIB: New CAPE and CIN parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1155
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
    
    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    
    result=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
    [ "$result" = "0 7" -o "$result" = "0 3" ]
}

#########################
# GRIB2 representation
#########################
#      paramId "shortName units name"
g2_wmo 228231  'mlcape50 J kg**-1 Mixed-layer CAPE in the lowest 50 hPa'
g2_wmo 228232  'mlcin50 J kg**-1 Mixed-layer CIN in the lowest 50 hPa'
g2_wmo 228233  'mlcape100 J kg**-1 Mixed-layer CAPE in the lowest 100 hPa'
g2_wmo 228234  'mlcin100 J kg**-1 Mixed-layer CIN in the lowest 100 hPa'
g2_wmo 228235  'mucape J kg**-1 Most-unstable CAPE'
g2_wmo 228236  'mucin J kg**-1 Most-unstable CIN'
g2_wmo 228237  'mudlp Pa Departure level of the most unstable parcel expressed as Pressure'

# Test for missing scaleFactorOfFirstFixedSurface and scaledValueOfFirstFixedSurface
# ----------------------------------------------------------------------------------
# Pick a sample GRIB2 file whose keys are NOT missing
sample_notmiss=$samples_dir/gg_sfc_grib2.tmpl
# grib_check_key_equals $sample_notmiss 'scaleFactorOfFirstFixedSurface,scaledValueOfFirstFixedSurface' '0 0'

$tools_dir/grib_set -s paramId=228235 $sample_notmiss $temp
grib_check_key_equals $temp 'scaleFactorOfFirstFixedSurface,scaledValueOfFirstFixedSurface' 'MISSING MISSING'
$tools_dir/grib_set -s discipline=0,parameterCategory=7,parameterNumber=6,typeOfFirstFixedSurface=17 \
    $sample_notmiss $temp
# grib_check_key_equals $temp 'paramId,shortName' '0 unknown'


$tools_dir/grib_set -s paramId=228236 $sample_notmiss $temp
grib_check_key_equals $temp 'scaleFactorOfFirstFixedSurface,scaledValueOfFirstFixedSurface' 'MISSING MISSING'
$tools_dir/grib_set -s discipline=0,parameterCategory=7,parameterNumber=7,typeOfFirstFixedSurface=17 \
    $sample_notmiss $temp
# grib_check_key_equals $temp 'paramId,shortName' '0 unknown'


$tools_dir/grib_set -s paramId=228237 $sample_notmiss $temp
grib_check_key_equals $temp 'scaleFactorOfFirstFixedSurface,scaledValueOfFirstFixedSurface' 'MISSING MISSING'
$tools_dir/grib_set -s discipline=0,parameterCategory=3,parameterNumber=0,typeOfFirstFixedSurface=17 \
    $sample2 $temp
grib_check_key_equals $temp 'paramId,shortName' '228237 mudlp'



rm -f $temp
