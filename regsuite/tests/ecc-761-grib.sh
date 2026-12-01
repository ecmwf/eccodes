#!/bin/sh

# DESCRIPTION: ECC-761: add probability parameters to comply with new GDPFS Manual

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-761
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

#### ====================================
#### EXISTING PARAMETERS
#### ====================================

# Backward compatibility. Local codes should still be recognized
# --------------------------------------------------------------
${tools_dir}/grib_set -s discipline=192,parameterCategory=131,parameterNumber=85 $sample2 $temp
grib_check_key_equals $temp 'centre,paramId,shortName,name' 'ecmf 131085 tpg100 Total precipitation of at least 100 mm'

# Newly created GRIB must use WMO codes
# ----------------------------------------
${tools_dir}/grib_set -s paramId=131085 $sample2 $temp
grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber,probabilityType" "0 1 52 3"

KEYS0='paramId,discipline,parameterCategory,parameterNumber,typeOfStatisticalProcessing,probabilityType'
${tools_dir}/grib_set -s stepType=accum,paramId=131085 $sample2 $temp
grib_check_key_equals $temp $KEYS0 "131085 0 1 52 1 3"

# Decode with other centre
# -------------------------
${tools_dir}/grib_set -s \
  centre=0,stepType=accum,discipline=0,parameterCategory=1,parameterNumber=52,productDefinitionTemplateNumber=9,scaleFactorOfLowerLimit=0,scaledValueOfLowerLimit=100,probabilityType=3 \
  $sample2 $temp
grib_check_key_equals $temp paramId 131085

# Newly created GRIB with another centre must use WMO codes
# ---------------------------------------------------------
${tools_dir}/grib_set -s centre=0,paramId=131085 $sample2 $temp
grib_check_key_equals $temp "paramId,discipline,parameterCategory,parameterNumber,probabilityType" "131085 0 1 52 3"


#### ====================================
#### NEW PARAMETERS
#### ====================================
${tools_dir}/grib_set -s paramId=131098 $sample2 $temp
grib_check_key_equals $temp "paramId,shortName,name" "131098 tpg25 Total precipitation of at least 25 mm"

${tools_dir}/grib_set -s \
   discipline=0,parameterCategory=1,parameterNumber=52,typeOfStatisticalProcessing=1,probabilityType=3,typeOfFirstFixedSurface=1,productDefinitionTemplateNumber=9,scaledValueOfLowerLimit=25,scaleFactorOfLowerLimit=0 \
   $sample2 $temp
grib_check_key_equals $temp paramId 131098


# 131099
${tools_dir}/grib_set -s paramId=131099 $sample2 $temp
grib_check_key_equals $temp "paramId,shortName,name" "131099 tpg50 Total precipitation of at least 50 mm"

${tools_dir}/grib_set -s \
    discipline=0,parameterCategory=1,parameterNumber=52,typeOfStatisticalProcessing=1,probabilityType=3,typeOfFirstFixedSurface=1,productDefinitionTemplateNumber=9,scaledValueOfLowerLimit=50,scaleFactorOfLowerLimit=0 \
    $sample2 $temp
grib_check_key_equals $temp paramId 131099


## 131100
${tools_dir}/grib_set -s paramId=131100 $sample2 $temp
grib_check_key_equals $temp "paramId,shortName,name" "131100 10fgg10 10 metre wind gust of at least 10 m/s"

${tools_dir}/grib_set -s shortName=10fgg10 $sample2 $temp
grib_check_key_equals $temp "paramId,shortName,name" "131100 10fgg10 10 metre wind gust of at least 10 m/s"


${tools_dir}/grib_set -s \
    discipline=0,parameterCategory=2,parameterNumber=22,scaleFactorOfFirstFixedSurface=0,scaledValueOfFirstFixedSurface=10,typeOfStatisticalProcessing=2,probabilityType=3,typeOfFirstFixedSurface=103,productDefinitionTemplateNumber=9,scaleFactorOfLowerLimit=0,scaledValueOfLowerLimit=10 \
    $sample2 $temp
grib_check_key_equals $temp paramId 131100



# Clean up
# ----------
rm -f $temp
