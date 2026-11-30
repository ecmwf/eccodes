#!/bin/sh

# DESCRIPTION: ECC-1123: CARRA (non UERRA) parameters (bunch 1)

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1123
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl
KEYS="shortName,units,name"

g2_wmo()
{
    paramID=$1
    expected=$2

    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,stepType=accum,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    
    result=`$tools_dir/grib_get -p discipline $temp`
    [ "$result" = "0" ]
}


# New parameters
# ------------------
#      paramId "shortName units name"
g2_wmo 260001  "tcolg kg m**-2 Total column vertically-integrated graupel (snow pellets)"
g2_wmo 235017  "tisemf N m**-2 s Time integral of surface eastward momentum flux"
g2_wmo 235018  "tisnmf N m**-2 s Time integral of surface northward momentum flux"
g2_wmo 235015  "tirf kg m**-2 Time integral of rain flux"

${tools_dir}/grib_set -s \
  stepType=accum,discipline=0,parameterCategory=2,parameterNumber=17,typeOfStatisticalProcessing=1,typeOfFirstFixedSurface=1,typeOfSecondFixedSurface=255 \
  $sample2 $temp
grib_check_key_equals $temp paramId 235017


${tools_dir}/grib_set -s \
  stepType=accum,discipline=0,parameterCategory=2,parameterNumber=18,typeOfStatisticalProcessing=1,typeOfFirstFixedSurface=1,typeOfSecondFixedSurface=255 \
  $sample2 $temp
grib_check_key_equals $temp paramId 235018

${tools_dir}/grib_set -s \
  stepType=accum,discipline=0,parameterCategory=1,parameterNumber=65,typeOfStatisticalProcessing=1,typeOfFirstFixedSurface=1,typeOfSecondFixedSurface=255 \
  $sample2 $temp
grib_check_key_equals $temp paramId 235015


${tools_dir}/grib_set -s \
  discipline=0,parameterCategory=1,parameterNumber=74,typeOfFirstFixedSurface=1,typeOfSecondFixedSurface=8 \
  $sample2 $temp
grib_check_key_equals $temp paramId 260001


# 174096 UK Met office version
# ------------------------------
${tools_dir}/grib_set -s centre=egrr,paramId=174096 $sample2 $temp
grib_check_key_equals $temp 'paramId,name,cfVarName,shortName' '174096 2 metre specific humidity sh2 2sh'
grib_check_key_equals $temp scaledValueOfFirstFixedSurface,scaleFactorOfFirstFixedSurface '15 1'
grib_check_key_equals $temp 'level:d' '1.5'

# Generic
${tools_dir}/grib_set -s centre=255,paramId=174096 $sample2 $temp
grib_check_key_equals $temp 'paramId,name,cfVarName,shortName' '174096 2 metre specific humidity sh2 2sh'
grib_check_key_equals $temp scaledValueOfFirstFixedSurface,scaleFactorOfFirstFixedSurface '2 0'
grib_check_key_equals $temp 'level:d' '2'



# Param 78
# ---------
${tools_dir}/grib_set -s \
   centre=255,discipline=0,parameterCategory=1,parameterNumber=69,typeOfFirstFixedSurface=1,typeOfSecondFixedSurface=8 \
   $sample2 $temp
grib_check_key_equals $temp paramId 78


# Param 79
# ---------
${tools_dir}/grib_set -s \
   centre=255,discipline=0,parameterCategory=1,parameterNumber=70,typeOfFirstFixedSurface=1,typeOfSecondFixedSurface=8 \
   $sample2 $temp
grib_check_key_equals $temp paramId 79


rm -f $temp
