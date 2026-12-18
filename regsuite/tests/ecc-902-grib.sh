#!/bin/sh

# DESCRIPTION: ECC-902: UERRA: wind speed fields match different paramIds

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-902
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl


input=$my_data/uerra.ws100.grib2
grib_check_key_equals $input "paramId,shortName" "10 ws"

input=$my_data/uerra.ws200.grib2
grib_check_key_equals $input "paramId,shortName" "10 ws"


$tools_dir/grib_set -s paramId=10 $sample2 $temp
grib_check_key_equals $input "paramId,shortName,discipline,parameterCategory,parameterNumber" "10 ws 0 2 1"

$tools_dir/grib_set -s productionStatusOfProcessedData=9,paramId=10 $sample2 $temp
grib_check_key_equals $input "paramId,shortName,discipline,parameterCategory,parameterNumber" "10 ws 0 2 1"

rm -f $temp
