#!/bin/sh

# DESCRIPTION: ECC-1662: GRIB2: new ocean parameters for OCEAN6

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1662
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
    
    # may need stepType=accum
    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]

    result=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
    [ "$result" = "10 2" ]
}
g2_wmo_accum()
{
    paramID=$1
    expected=$2

    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s stepType=accum,centre=255,paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]

    result=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
    [ "$result" = "10 2" ]
}


g2_wmo_instant 262021 "six m s**-1 X-component of sea ice velocity"
g2_wmo_instant 262022 "siy m s**-1 Y-component of sea ice velocity"

g2_wmo_accum 263021 "avg_six m s**-1 Time-mean X-component of sea ice velocity"
g2_wmo_accum 263022 "avg_siy m s**-1 Time-mean Y-component of sea ice velocity"

#g2_wmo 262023 "icesalt g kg**-1 Sea ice salinity"
#g2_wmo 263023 "avg_icesalt g kg**-1 Time-mean Sea ice salinity"

# Cleanup
rm -f $temp
