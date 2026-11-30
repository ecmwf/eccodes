#!/bin/sh

# DESCRIPTION: GRIB-848 mn2t6 and mx2t6
# DISABLED: fails since MTG2

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=848
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
tempSample=$TMPDIR/temp.sam.$my_ID.grib
temp=$TMPDIR/temp.$my_ID.grib

K1="discipline=0,parameterCategory=0,parameterNumber=0"
K2="typeOfFirstFixedSurface=103,scaledValueOfFirstFixedSurface=2,scaleFactorOfFirstFixedSurface=0"
K3="lengthOfTimeRange=6"
K4="lengthOfTimeRange=66"
KEYS="$K1,$K2,$K3"

test_params()
{
    sample=$1
    
    $tools_dir/grib_set -s paramId=121 $sample $temp    #mx2t6
    grib_check_key_equals $temp "lengthOfTimeRange" 6

    $tools_dir/grib_set -s paramId=122 $sample $temp    #mn2t6
    grib_check_key_equals $temp "lengthOfTimeRange" 6

    $tools_dir/grib_set -s "$KEYS,typeOfStatisticalProcessing=2" $sample $temp #max
    grib_check_key_equals $temp "paramId,shortName" "121 mx2t6"

    $tools_dir/grib_set -s "$KEYS,typeOfStatisticalProcessing=3" $sample $temp #min
    grib_check_key_equals $temp "paramId,shortName" "122 mn2t6"

    # Test with different lengthOfTimeRange. It should match plain "2 metre temp"
    #$tools_dir/grib_set -s "$K1,$K2,$K4,typeOfStatisticalProcessing=3" $sample $temp
    #grib_check_key_equals $temp "paramId,shortName" "167 2t"
}

# ECMWF codings
# ----------------------------------------
$tools_dir/grib_set -s productDefinitionTemplateNumber=8 $sample2 $tempSample
test_params $tempSample

# UKMO codings
# ----------------------------------------
$tools_dir/grib_set -s centre=egrr,productDefinitionTemplateNumber=8 $sample2 $tempSample
test_params $tempSample


rm -f $temp $tempSample
