#!/bin/sh

# DESCRIPTION: GRIB-639: virtual keys in templates 4.5 and 4.9

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=639
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.${my_ID}.grib

K1="productDefinitionTemplateNumber=5"
K2="scaledValueOfLowerLimit=5,scaleFactorOfLowerLimit=1"
K3="scaledValueOfUpperLimit=65,scaleFactorOfUpperLimit=-2"

$tools_dir/grib_set -s $K1,$K2,$K3 $sample2 $temp
grib_check_key_equals $temp lowerLimit,upperLimit "0.5 6500"

###
K1="productDefinitionTemplateNumber=9"
K2="scaledValueOfLowerLimit=5,scaleFactorOfLowerLimit=1"
K3="scaledValueOfUpperLimit=65,scaleFactorOfUpperLimit=-2"

$tools_dir/grib_set -s $K1,$K2,$K3 $sample2 $temp
grib_check_key_equals $temp lowerLimit,upperLimit "0.5 6500"

rm -f $temp
