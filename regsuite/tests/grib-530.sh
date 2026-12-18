#!/bin/sh

# DESCRIPTION: GRIB-530: PDT 4.44 inconsistent with specifications

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=530
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.$my_ID.grib2
sample1=$samples_dir/GRIB2.tmpl
sample2=$samples_dir/sh_ml_grib2.tmpl

test_decode()
{
   input=$1
   grib_check_key_equals $input forecastTime                    0
   grib_check_key_equals $input typeOfFirstFixedSurface         20
   grib_check_key_equals $input scaleFactorOfFirstFixedSurface  3
   grib_check_key_equals $input scaledValueOfFirstFixedSurface  2
   grib_check_key_equals $input typeOfSecondFixedSurface        255
   grib_check_key_equals $input scaleFactorOfSecondFixedSurface MISSING
   grib_check_key_equals $input scaledValueOfSecondFixedSurface MISSING
}

test_bytes()
{
   input=$1
   num_bytes=$2
   if [ $num_bytes -eq 2 ]; then
      text='32-33 *forecastTime'
   else
      text='32-35 *forecastTime'
   fi
   ${tools_dir}/grib_dump -O $input | grep -q "$text"
}

# Decoding template 4.44
# Try a plain grib2 message as well as one with 'pv' array
##########################################################
input=${my_data}/4_octets.grib2
grib_check_key_equals $input productDefinitionTemplateNumber 44
test_decode $input
test_bytes $input 4

input=${my_data}/4_octets.pv.grib2
grib_check_key_equals $input productDefinitionTemplateNumber 44
test_decode $input
test_bytes $input 4

input=${my_data}/2_octets.grib2
grib_check_key_equals $input productDefinitionTemplateNumber 44
test_decode $input
test_bytes $input 2

input=${my_data}/2_octets.pv.grib2
grib_check_key_equals $input productDefinitionTemplateNumber 44
test_decode $input
test_bytes $input 2

# Encoding template 4.44
# Create a plain grib2 message as well as one with 'pv' array
# Newly created gribs must have 2 octets as per WMO specs
#############################################################
K1="productDefinitionTemplateNumber=44"
K2="typeOfFirstFixedSurface=20"
K3="scaleFactorOfFirstFixedSurface=3"
K4="scaledValueOfFirstFixedSurface=2"
KEYS="$K1,$K2,$K3,$K4"

${tools_dir}/grib_set -s $KEYS $sample1 $tempGrib
test_decode $tempGrib
test_bytes $tempGrib 2

${tools_dir}/grib_set -s $KEYS $sample2 $tempGrib
test_decode $tempGrib
test_bytes $tempGrib 2

#
# Encode template 4.45 - always 4 bytes
#
K1="productDefinitionTemplateNumber=45"
K2="typeOfFirstFixedSurface=20"
K3="scaleFactorOfFirstFixedSurface=3"
K4="scaledValueOfFirstFixedSurface=2"
KEYS="$K1,$K2,$K3,$K4"

${tools_dir}/grib_set -s $KEYS $sample1 $tempGrib
grib_check_key_equals $tempGrib productDefinitionTemplateNumber 45
test_decode $tempGrib
test_bytes $tempGrib 4



rm -f $tempGrib
