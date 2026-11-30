#!/bin/sh

# DESCRIPTION: ECC-877/ECC-994: S2S ocean parameters Mean sea water temperature in upper 300 m

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-877
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempS2S=$TMPDIR/temp.test.${my_ID}.s2s.tmpl
sample2=$samples_dir/GRIB2.tmpl

${tools_dir}/grib_set -s paramId=151127 $sample2 $temp
grib_check_key_equals $temp discipline,parameterCategory,parameterNumber,typeOfFirstFixedSurface,typeOfSecondFixedSurface '10 4 15 160 160'
grib_check_key_equals $temp shortName,name 'mswt300m Mean sea water temperature in the upper 300 m'

# 151126 is for S2S. See ECC-1342
${tools_dir}/grib_set -s productionStatusOfProcessedData=6 $sample2 $tempS2S
${tools_dir}/grib_set -s stepType=avg,paramId=151126 $tempS2S $temp
grib_check_key_equals $temp discipline,parameterCategory,parameterNumber,typeOfFirstFixedSurface,typeOfSecondFixedSurface '10 4 18 160 160'
grib_check_key_equals $temp shortName,name 'mswpt300m Mean sea water potential temperature in the upper 300 m'


rm -f $temp $tempS2S
