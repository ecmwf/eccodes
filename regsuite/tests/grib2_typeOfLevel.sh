#!/bin/sh

# DESCRIPTION: GRIB2 typeOfLevel: Test concept matching

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=GRIB2_typeOfLevel
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

do_checks()
{
    sample=$1

    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=2,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'cloudBase'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=3,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'cloudTop'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=4,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'isothermZero' 
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=5,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'adiabaticCondensation'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=6,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'maxWind'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=7,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'tropopause'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=8,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'nominalTop'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=9,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'seaBottom'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=10,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'atmosphere'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=20,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'isothermal'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=100,pressureUnits='hPa',typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'isobaricInhPa'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=100,typeOfSecondFixedSurface=100 $sample $temp; grib_check_key_equals $temp typeOfLevel  'isobaricLayer'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=101,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'meanSea'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=102,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'heightAboveSea'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=102,typeOfSecondFixedSurface=102 $sample $temp; grib_check_key_equals $temp typeOfLevel  'heightAboveSeaLayer'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=103,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'heightAboveGround'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=103,typeOfSecondFixedSurface=103 $sample $temp; grib_check_key_equals $temp typeOfLevel  'heightAboveGroundLayer'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=104,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'sigma'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=104,typeOfSecondFixedSurface=104 $sample $temp; grib_check_key_equals $temp typeOfLevel  'sigmaLayer'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=105,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'hybrid'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=118,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'hybridHeight'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=105,typeOfSecondFixedSurface=105 $sample $temp; grib_check_key_equals $temp typeOfLevel  'hybridLayer'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=106,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'depthBelowLand'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=106,typeOfSecondFixedSurface=106 $sample $temp; grib_check_key_equals $temp typeOfLevel  'depthBelowLandLayer'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=107,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'theta'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=107,typeOfSecondFixedSurface=107 $sample $temp; grib_check_key_equals $temp typeOfLevel  'thetaLayer'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=108,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'pressureFromGround'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=108,typeOfSecondFixedSurface=108 $sample $temp; grib_check_key_equals $temp typeOfLevel  'pressureFromGroundLayer'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=109,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'potentialVorticity'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=111,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'eta'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=151,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'soil'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=151,typeOfSecondFixedSurface=151 $sample $temp; grib_check_key_equals $temp typeOfLevel  'soilLayer'
    ${tools_dir}/grib_set -s genVertHeightCoords=1,typeOfFirstFixedSurface=150,NV=6 $sample $temp; grib_check_key_equals $temp typeOfLevel  'generalVertical'
    ${tools_dir}/grib_set -s genVertHeightCoords=1,typeOfFirstFixedSurface=150,typeOfSecondFixedSurface=150,NV=6 $sample $temp; grib_check_key_equals $temp typeOfLevel  'generalVerticalLayer'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=160,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'depthBelowSea'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=1,typeOfSecondFixedSurface=8 $sample $temp; grib_check_key_equals $temp typeOfLevel  'entireAtmosphere'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=1,typeOfSecondFixedSurface=9 $sample $temp; grib_check_key_equals $temp typeOfLevel  'entireOcean'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=114,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'snow'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=114,typeOfSecondFixedSurface=114 $sample $temp; grib_check_key_equals $temp typeOfLevel  'snowLayer'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=160,scaleFactorOfFirstFixedSurface=0,scaledValueOfFirstFixedSurface=0,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'oceanSurface'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=160,typeOfSecondFixedSurface=160 $sample $temp; grib_check_key_equals $temp typeOfLevel  'depthBelowSeaLayer'
    ${tools_dir}/grib_set -s typeOfFirstFixedSurface=169,typeOfSecondFixedSurface=255 $sample $temp; grib_check_key_equals $temp typeOfLevel  'mixedLayerDepthByDensity'
}

# Build a sample file that does not have ecmwf as centre
temp_sample2=$TMPDIR/temp.test.sample.${my_ID}
${tools_dir}/grib_set -s centre=0 $sample2 $temp_sample2

# Test with centre=ecmwf
do_checks $sample2
# Test with centre=0
do_checks $temp_sample2


rm -f $temp $temp_sample2
