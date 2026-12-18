#!/bin/sh

# DESCRIPTION: GRIB-879 Concepts for parameters with 'lengthOfTimeRange' MUST define the time units

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=879
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
tempSample=$TMPDIR/temp.sam.$my_ID.grib
temp=$TMPDIR/temp.$my_ID.grib

params="121 122 228028 51 52 228026 228027"
for pid in $params; do
    $tools_dir/grib_set -s productDefinitionTemplateNumber=11,paramId=$pid $sample2 $temp
    grib_check_key_equals $temp indicatorOfUnitForTimeRange 1  #1=hour
done

# Check for message whose unit is NOT hours. Try param codings for 228027 (mn2t3)
K0="productDefinitionTemplateNumber=11"
K1="discipline=0,parameterCategory=0,parameterNumber=0,lengthOfTimeRange=3"
K2="typeOfFirstFixedSurface=103,scaleFactorOfFirstFixedSurface=0,scaledValueOfFirstFixedSurface=2"
K3="typeOfStatisticalProcessing=3"
$tools_dir/grib_set -s "$K0,$K1,$K2,$K3,indicatorOfUnitForTimeRange=0" $sample2 $temp
pid=`$tools_dir/grib_get -p paramId $temp`
[ "$pid" != "228027" ]
sn=`$tools_dir/grib_get -p shortName $temp`
[ "$sn" != "mn2t3" ]


# ----------------------------------------
rm -f $temp $tempSample
