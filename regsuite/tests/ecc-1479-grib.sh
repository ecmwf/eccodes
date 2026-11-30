#!/bin/sh

# DESCRIPTION: ECC-1479: Add correct GRIB2 definitions to discipline 192 definitions

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1479
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,units,name"
g2_wmo_instant()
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

    result=`$tools_dir/grib_get -p discipline $temp`
    [ $result -lt 2 ]  # 0 or 1
    result=`$tools_dir/grib_get -p parameterCategory $temp`
    [ $result -lt 5 ] # 2, 3, 4
}
g2_wmo_accum()
{
    paramID=$1
    expected=$2

    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,stepType=accum,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    result=`$tools_dir/grib_get -p discipline $temp`
    [ $result -lt 2 ]  # 0 or 1
    result=`$tools_dir/grib_get -p parameterCategory $temp`
    [ $result -lt 5 ] # 2, 3, 4
}

# paramID, shortName, units, name
g2_wmo_instant 228094 "ist K Ice temperature"
g2_wmo_instant 159    "blh m Boundary layer height"

g2_wmo_accum 57       "uvb J m**-2 Surface downward UV radiation"
g2_wmo_accum 58       "par J m**-2 Photosynthetically active radiation at the surface"
g2_wmo_accum 197      "gwd J m**-2 Gravity wave dissipation"

rm -f $temp
