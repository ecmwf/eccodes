#!/bin/sh

# DESCRIPTION: parameter orderings

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=param-order1
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
sample2=$samples_dir/GRIB2.tmpl

temp1=$TMPDIR/temp1.${my_ID}.grib
temp2=$TMPDIR/temp2.${my_ID}.grib
tempSample=$TMPDIR/temp.sample.${my_ID}.grib

$tools_dir/grib_set -s productDefinitionTemplateNumber=8 $sample2 $tempSample

###
### large scale precipitation
######################################
KEYS1="discipline=0,parameterCategory=1,parameterNumber=54"
KEYS2="typeOfFirstFixedSurface=1,typeOfStatisticalProcessing=1"

$tools_dir/grib_set -s $KEYS1,$KEYS2 $tempSample $temp1  #3062   lsp
$tools_dir/grib_set -s $KEYS1        $tempSample $temp2  #260050 rate

r=`$tools_dir/grib_get -n parameter $temp1`
[ "$r" = "ecmf 3062 lsp kg m**-2 Large-scale precipitation" ]

r=`$tools_dir/grib_get -n parameter $temp2`
[ "$r" = "ecmf 260050 lsprate kg m**-2 s**-1 Large scale precipitation rate" ]

$tools_dir/grib_set -s paramId=3062   $tempSample $temp1
$tools_dir/grib_set -s paramId=260050 $tempSample $temp2
grib_check_key_equals $temp1 "paramId,shortName" "3062 lsp"
grib_check_key_equals $temp2 "paramId,shortName" "260050 lsprate"

###
### Virtual potential temperature
######################################
KEYS1="discipline=0,parameterCategory=0,parameterNumber=15"
$tools_dir/grib_set -s $KEYS1 $tempSample $temp1  #3012

r=`$tools_dir/grib_get -n parameter $temp1`
[ "$r" = "ecmf 3012 vptmp K Virtual potential temperature" ]

$tools_dir/grib_set -s paramId=3012 $tempSample $temp1
grib_check_key_equals $temp1 "paramId,shortName" "3012 vptmp"


#######################################
rm -f $temp1 $temp2 $tempSample
