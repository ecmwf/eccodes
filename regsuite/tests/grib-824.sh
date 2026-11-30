#!/bin/sh

# DESCRIPTION: GRIB-824: change mean rate parameters to use WMO codes

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=824
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.${my_ID}.grib
sampleTemp=$TMPDIR/temp.sample.${my_ID}.grib

create_param_g2()
{
    sample=$1
    d=$2  # discipline
    c=$3  # category
    n=$4  # number
    p=$5  # paramId
    
    # set d,c,n -> expect paramId
    $tools_dir/grib_set -s discipline=$d,parameterCategory=$c,parameterNumber=$n,typeOfStatisticalProcessing=0 $sample $temp
    grib_check_key_equals $temp paramId $p
    
    # Reverse
    $tools_dir/grib_set -s paramId=$p $sample $temp
    grib_check_key_equals $temp discipline,parameterCategory,parameterNumber,stepType "$d $c $n avg"
}

######################################################
check_params()
{
    _sample2=$1

    create_param_g2 $_sample2 0 0 22  235001
    create_param_g2 $_sample2 0 0 23  235002
    create_param_g2 $_sample2 0 0 24  235003
    create_param_g2 $_sample2 0 0 25  235004
    create_param_g2 $_sample2 0 0 26  235005
    create_param_g2 $_sample2 0 1 108 235006
    create_param_g2 $_sample2 0 2 39  235007
    create_param_g2 $_sample2 0 2 40  235008
    create_param_g2 $_sample2 0 3 27  235009
    create_param_g2 $_sample2 0 3 28  235010
    create_param_g2 $_sample2 0 3 29  235011
    create_param_g2 $_sample2 0 3 30  235012
}
######################################################
# Create a sample which has the key typeOfStatisticalProcessing
# Use it in the tests for mean rate params
$tools_dir/grib_set -s productDefinitionTemplateNumber=8 $sample2 $sampleTemp
check_params $sampleTemp

# Change centre to be non-ECMWF
$tools_dir/grib_set -s productDefinitionTemplateNumber=8,centre=250 $sample2 $sampleTemp
check_params $sampleTemp

rm -f $temp $sampleTemp
