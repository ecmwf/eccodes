#!/bin/sh

# DESCRIPTION: ECC-972: Add WMO GRIB2 definitions to CERRA/CARRA parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-972
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
temp1=$TMPDIR/temp.test.${my_ID}.1
temp2=$TMPDIR/temp.test.${my_ID}.2
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,units,name"

g2_wmo()
{
    paramID=$1
    expected=$2
    _d=$3
    _c=$4
    _n=$5
    
    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,stepType=accum,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    
    result=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`
    [ "$result" = "$_d $_c $_n" ]
}

g2_wmo 210 "ssrc J m**-2 Surface net short-wave (solar) radiation, clear sky"  0 4 11
g2_wmo 211 "strc J m**-2 Surface net long-wave (thermal) radiation, clear sky" 0 5 6


# Test legacy
$tools_dir/grib_set -s discipline=192,parameterCategory=128,parameterNumber=210 $sample2 $temp
grib_check_key_equals $temp paramId   '210'
grib_check_key_equals $temp shortName 'ssrc'
grib_check_key_equals $temp name      'Surface net short-wave (solar) radiation, clear sky'
grib_check_key_equals $temp cfVarName 'ssrc'
grib_check_key_equals $temp cfName    'surface_net_downward_shortwave_flux_assuming_clear_sky'
grib_check_key_equals $temp units     'J m**-2'
$tools_dir/grib_set -s discipline=192,parameterCategory=128,parameterNumber=211 $sample2 $temp
grib_check_key_equals $temp paramId   '211'
grib_check_key_equals $temp shortName 'strc'
grib_check_key_equals $temp name      'Surface net long-wave (thermal) radiation, clear sky'
grib_check_key_equals $temp cfVarName 'strc'
grib_check_key_equals $temp cfName    'surface_net_downward_longwave_flux_assuming_clear_sky'
grib_check_key_equals $temp units     'J m**-2'


rm -f $temp

# Convert g1 -> g2
$tools_dir/grib_set -s paramId=210 $sample1 $temp1
$tools_dir/grib_set -s stepType=accum,edition=2 $temp1 $temp2
grib_check_key_equals $temp2 shortName ssrc

$tools_dir/grib_set -s paramId=211 $sample1 $temp1
$tools_dir/grib_set -s stepType=accum,edition=2 $temp1 $temp2
grib_check_key_equals $temp2 shortName strc


rm -f $temp $temp1 $temp2
