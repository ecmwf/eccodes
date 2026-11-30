#!/bin/sh

# DESCRIPTION: GRIB-909: GRIB-API parameters changes for UERRA

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=909
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib
tempSample=$TMPDIR/temp.sample.$my_ID.grib

$tools_dir/grib_set -s centre=250 $sample2 $tempSample

KEYS="shortName,units,name"

g2_test()
{
    paramID=$1
    sample=$2
    expected=$3

    $tools_dir/grib_set -s paramId=$paramID $sample $temp
    k=`$tools_dir/grib_get -p $KEYS $temp`
    [ "$k" = "$expected" ]
    disc=`$tools_dir/grib_get -p discipline $temp`
    [ "$disc" != "192" ]
}

# Special version for params with typeOfStatisticalProcessing
g2_test_accum()
{
    paramID=$1
    expected=$2

    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $tempSample $temp
    k=`$tools_dir/grib_get -p $KEYS $temp`
    [ "$k" = "$expected" ]
    disc=`$tools_dir/grib_get -p discipline $temp`
    [ "$disc" != "192" ]
}

g2_test_surface()
{
    paramID=$1

    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $tempSample $temp
    grib_check_key_equals $temp typeOfFirstFixedSurface:i 1
}

g2_wmo()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib2 sample
   g2_test $paramID $sample2 "$expected"

   # Test with generic grib2 sample
   g2_test $paramID $tempSample "$expected"
}

################################################
#      paramId shortName   units   name
g2_wmo 260242 "2r % 2 metre relative humidity"
g2_wmo 3031   "wdir Degree true Wind direction"
g2_wmo 260260 "10wdir Degree true 10 metre wind direction"
g2_wmo 260262 "sdirswrf W m**-2 Surface direct short-wave radiation flux"
g2_wmo 260263 "sdifswrf W m**-2 Surface diffuse short-wave radiation flux"

g2_wmo 260361 "sdswrfcs W m**-2 Surface downward short-wave radiation flux, clear sky"
g2_wmo 260362 "suswrfcs W m**-2 Surface upward short-wave radiation flux, clear sky"
g2_wmo 260363 "sdlwrfcs W m**-2 Surface downward long-wave radiation flux, clear sky"
g2_wmo 260365 "percr kg m**-2 s**-1 Percolation rate"
g2_wmo 260364 "sohf W m**-2 Soil heat flux"
g2_wmo 260367 "sod m Soil depth"

# g2_test_accum 260423 "adswrf_cs J m**-2 Accumulated surface downward short-wave radiation flux, clear sky"
g2_test_accum 260427 "auswrf_cs J m**-2 Accumulated surface upward short-wave radiation flux, clear sky"
#g2_test_accum 260428 "adlwrf_cs J m**-2 Accumulated surface downward long-wave radiation flux, clear sky"
g2_test_accum 260430 "perc kg m**-2 Percolation"

# Check surface parameters have typeOfFirstFixedSurface==1
#g2_test_surface 260423
g2_test_surface 260427
# g2_test_surface 260428

# Special test for evaporation params
# ------------------------------------
#g2_wmo 260258 "evarate kg m**-2 s**-1 Evaporation rate"
g2_test_accum 260259 "eva kg m**-2 Evaporation"

EV_KEYS1="discipline=0,parameterCategory=1,parameterNumber=79"
EV_KEYS2="typeOfFirstFixedSurface=1,typeOfStatisticalProcessing=1,stepType=accum"
$tools_dir/grib_set -s $EV_KEYS1 $tempSample $temp
grib_check_key_equals $temp "paramId" 232

$tools_dir/grib_set -s $EV_KEYS1,$EV_KEYS2 $tempSample $temp
grib_check_key_equals $temp "paramId" 260259


# High cloud cover
# ------------------------------------
g2_wmo 3075   "hcc % High cloud cover"
HCC_KEYS="discipline=0,parameterCategory=6,parameterNumber=5"
$tools_dir/grib_set -s $HCC_KEYS $tempSample $temp
grib_check_key_equals $temp "paramId" 3075

# Medium cloud cover
# ------------------------------------
g2_wmo 3074   "mcc % Medium cloud cover"
HCC_KEYS="discipline=0,parameterCategory=6,parameterNumber=4"
$tools_dir/grib_set -s $HCC_KEYS $tempSample $temp
grib_check_key_equals $temp "paramId" 3074

# Low cloud cover
# ------------------------------------
g2_wmo 3073   "lcc % Low cloud cover"
HCC_KEYS="discipline=0,parameterCategory=6,parameterNumber=3"
$tools_dir/grib_set -s $HCC_KEYS $tempSample $temp
grib_check_key_equals $temp "paramId" 3073

# Soil temperature
# ------------------------------------
g2_wmo 260360 "sot K Soil temperature"
STMP_KEYS="discipline=2,parameterCategory=3,parameterNumber=18"
$tools_dir/grib_set -s $STMP_KEYS $tempSample $temp
grib_check_key_equals $temp "paramId" 260360


# Time-integrated direct short wave radiation flux
# ------------------------------------------------
# g2_test_accum 260264 "tidirswrf J m**-2 Time-integrated surface direct short wave radiation flux" 


##############
# Clean up
rm -f $temp $tempSample
