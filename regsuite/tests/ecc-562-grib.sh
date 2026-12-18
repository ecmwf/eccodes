#!/bin/sh

# DESCRIPTION: ECC-562: Create GRIB2 local definition for EFAS data

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-562
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.test.${my_ID}
tempSample=$TMPDIR/temp.sample.${my_ID}

# Create a sample to start from which has local definition 41 for EFAS
${tools_dir}/grib_set \
   -s tablesVersion=19,setLocalDefinition=1,localDefinitionNumber=1,localDefinitionNumber=41,type=an,stream=efas \
   $sample2 $tempSample

# START DATE: 20070323  1200
# key anoffset is in hours

${tools_dir}/grib_set -s yearOfForecast=2007,monthOfForecast=3,dayOfForecast=23 $tempSample $temp
grib_check_key_equals $temp anoffset 0

${tools_dir}/grib_set -s yearOfForecast=2007,monthOfForecast=3,dayOfForecast=23,hourOfForecast=13 $tempSample $temp
grib_check_key_equals $temp anoffset 1

${tools_dir}/grib_set -s yearOfForecast=2007,monthOfForecast=3,dayOfForecast=23,hourOfForecast=18 $tempSample $temp
grib_check_key_equals $temp anoffset 6

${tools_dir}/grib_set -s yearOfForecast=2007,monthOfForecast=3,dayOfForecast=24,hourOfForecast=0 $tempSample $temp
grib_check_key_equals $temp anoffset 12

${tools_dir}/grib_set -s yearOfForecast=2007,monthOfForecast=3,dayOfForecast=24,hourOfForecast=06 $tempSample $temp
grib_check_key_equals $temp anoffset 18

${tools_dir}/grib_set -s yearOfForecast=2007,monthOfForecast=3,dayOfForecast=24,hourOfForecast=12 $tempSample $temp
grib_check_key_equals $temp anoffset 24

${tools_dir}/grib_set -s yearOfForecast=2007,monthOfForecast=3,dayOfForecast=24,hourOfForecast=13 $tempSample $temp
grib_check_key_equals $temp anoffset 25


${tools_dir}/grib_set -s yearOfForecast=2007,monthOfForecast=6,dayOfForecast=12,hourOfForecast=09 $tempSample $temp
grib_check_key_equals $temp anoffset 1941

###
rm -f $temp $tempSample
