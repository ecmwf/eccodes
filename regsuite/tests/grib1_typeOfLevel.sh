#!/bin/sh

# DESCRIPTION: GRIB1 typeOfLevel: Test concept matching

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=GRIB1_typeOfLevel
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl

do_checks()
{
    sample=$1
    _centre=`${tools_dir}/grib_get -p centre $sample`

    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=1 $sample $temp; grib_check_key_equals $temp typeOfLevel 'surface'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=2 $sample $temp; grib_check_key_equals $temp typeOfLevel 'cloudBase'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=3 $sample $temp; grib_check_key_equals $temp typeOfLevel 'cloudTop'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=4 $sample $temp; grib_check_key_equals $temp typeOfLevel 'isothermZero'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=5 $sample $temp; grib_check_key_equals $temp typeOfLevel 'adiabaticCondensation'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=6 $sample $temp; grib_check_key_equals $temp typeOfLevel 'maxWind'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=7 $sample $temp; grib_check_key_equals $temp typeOfLevel 'tropopause'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=8 $sample $temp; grib_check_key_equals $temp typeOfLevel 'nominalTop'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=9 $sample $temp; grib_check_key_equals $temp typeOfLevel 'seaBottom'

    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=100 $sample $temp; grib_check_key_equals $temp typeOfLevel 'isobaricInhPa'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=210 $sample $temp; grib_check_key_equals $temp typeOfLevel 'isobaricInPa'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=101 $sample $temp; grib_check_key_equals $temp typeOfLevel 'isobaricLayer'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=102 $sample $temp; grib_check_key_equals $temp typeOfLevel 'meanSea'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=121 $sample $temp; grib_check_key_equals $temp typeOfLevel 'isobaricLayerHighPrecision'

    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=141 $sample $temp; grib_check_key_equals $temp typeOfLevel 'isobaricLayerMixedPrecision'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=103 $sample $temp; grib_check_key_equals $temp typeOfLevel 'heightAboveSea'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=104 $sample $temp; grib_check_key_equals $temp typeOfLevel 'heightAboveSeaLayer'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=125 $sample $temp; grib_check_key_equals $temp typeOfLevel 'heightAboveGroundHighPrecision'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=105 $sample $temp; grib_check_key_equals $temp typeOfLevel 'heightAboveGround'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=106 $sample $temp; grib_check_key_equals $temp typeOfLevel 'heightAboveGroundLayer'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=107 $sample $temp; grib_check_key_equals $temp typeOfLevel 'sigma'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=108 $sample $temp; grib_check_key_equals $temp typeOfLevel 'sigmaLayer'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=128 $sample $temp; grib_check_key_equals $temp typeOfLevel 'sigmaLayerHighPrecision'

    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=109 $sample $temp; grib_check_key_equals $temp typeOfLevel 'hybrid'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=110 $sample $temp; grib_check_key_equals $temp typeOfLevel 'hybridLayer'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=111 $sample $temp; grib_check_key_equals $temp typeOfLevel 'depthBelowLand'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=112 $sample $temp; grib_check_key_equals $temp typeOfLevel 'depthBelowLandLayer'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=113 $sample $temp; grib_check_key_equals $temp typeOfLevel 'theta'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=114 $sample $temp; grib_check_key_equals $temp typeOfLevel 'thetaLayer'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=115 $sample $temp; grib_check_key_equals $temp typeOfLevel 'pressureFromGround'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=116 $sample $temp; grib_check_key_equals $temp typeOfLevel 'pressureFromGroundLayer'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=117 $sample $temp; grib_check_key_equals $temp typeOfLevel 'potentialVorticity'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=160 $sample $temp; grib_check_key_equals $temp typeOfLevel 'depthBelowSea'

    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=200,level=0 $sample $temp; grib_check_key_equals $temp typeOfLevel 'entireAtmosphere'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=201,level=0 $sample $temp; grib_check_key_equals $temp typeOfLevel 'entireOcean'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=211         $sample $temp; grib_check_key_equals $temp typeOfLevel 'oceanWave'
    ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=212         $sample $temp; grib_check_key_equals $temp typeOfLevel 'oceanMixedLayer'

    # Specific to a centre
    if [ "$_centre" = "eidb" ]; then
        ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=191 $sample $temp; grib_check_key_equals $temp typeOfLevel 'northTile'
        ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=192 $sample $temp; grib_check_key_equals $temp typeOfLevel 'northEastTile'
        ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=193 $sample $temp; grib_check_key_equals $temp typeOfLevel 'eastTile'
        ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=194 $sample $temp; grib_check_key_equals $temp typeOfLevel 'southEastTile'
        ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=195 $sample $temp; grib_check_key_equals $temp typeOfLevel 'southTile'
        ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=196 $sample $temp; grib_check_key_equals $temp typeOfLevel 'southWestTile'
        ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=197 $sample $temp; grib_check_key_equals $temp typeOfLevel 'westTile'
        ${tools_dir}/grib_set -s indicatorOfTypeOfLevel=198 $sample $temp; grib_check_key_equals $temp typeOfLevel 'northWestTile'
    fi
}

# Build a sample file that does not have ecmwf as centre
temp_sample1=$TMPDIR/temp.test.sample.${my_ID}
${tools_dir}/grib_set -s centre=0 $sample1 $temp_sample1

# Test with centre=ecmwf
do_checks $sample1

# Test with centre=eidb
${tools_dir}/grib_set -s centre=eidb $sample1 $temp_sample1
do_checks $temp_sample1


# Test with centre=0
do_checks $temp_sample1



rm -f $temp $temp_sample1
