#!/bin/sh

# DESCRIPTION: GRIB-641 Parameters with WMO definitions are in ECMWF local concepts

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=641
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.${my_ID}.grib
sampleTemp=$TMPDIR/temp.sample.${my_ID}.grib

######################################################
check_params()
{
    sample2=$1
    $tools_dir/grib_set -s discipline=0,parameterCategory=1,parameterNumber=85 $sample2 $temp
    grib_check_key_equals $temp paramId 75

    $tools_dir/grib_set -s discipline=0,parameterCategory=1,parameterNumber=86 $sample2 $temp
    grib_check_key_equals $temp paramId 76

    $tools_dir/grib_set -s discipline=0,parameterCategory=2,parameterNumber=32 $sample2 $temp
    grib_check_key_equals $temp paramId 77

    $tools_dir/grib_set -s discipline=0,parameterCategory=14,parameterNumber=1 $sample2 $temp
    grib_check_key_equals $temp paramId 203

    $tools_dir/grib_set -s discipline=0,parameterCategory=1,parameterNumber=83 $sample2 $temp
    grib_check_key_equals $temp paramId 246

    $tools_dir/grib_set -s discipline=0,parameterCategory=1,parameterNumber=84 $sample2 $temp
    grib_check_key_equals $temp paramId 247

    $tools_dir/grib_set -s discipline=0,parameterCategory=6,parameterNumber=32 $sample2 $temp
    grib_check_key_equals $temp paramId 248

    # ECC-1587
    $tools_dir/grib_set -s discipline=2,parameterCategory=0,parameterNumber=1,typeOfGeneratingProcess=9 $sample2 $temp
    grib_check_key_equals $temp paramId 173

    $tools_dir/grib_set -s discipline=10,parameterCategory=0,parameterNumber=3 $sample2 $temp
    grib_check_key_equals $temp paramId 140229

    $tools_dir/grib_set -s discipline=10,parameterCategory=0,parameterNumber=14 $sample2 $temp
    grib_check_key_equals $temp paramId 140230

    $tools_dir/grib_set -s discipline=10,parameterCategory=0,parameterNumber=15 $sample2 $temp
    grib_check_key_equals $temp paramId 140232
}
######################################################
# Check ecmf grib first
grib_check_key_equals $sample2 centre ecmf
check_params $sample2

# Change centre
$tools_dir/grib_set -s centre=edzw $sample2 $sampleTemp
check_params $sampleTemp


rm -f $temp $sampleTemp

