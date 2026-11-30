#!/bin/sh

# DESCRIPTION: GRIB-441 Create GRIB2 parameters for S2S project

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=441
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.grib2
sample_ecmf=$samples_dir/GRIB2.tmpl
sample_s2s=$TMPDIR/sample.s2s.$my_ID.grib2

# Create a GRIB2 for another centre
$tools_dir/grib_set -s centre=250,tablesVersion=30,productionStatusOfProcessedData=6 $sample_ecmf $sample_s2s

compare_expected_with_actual()
{
   [ "$1" = "$2" ]
}

# Ice Cover
##################
PID=31
EXPECT="$PID ci (0 - 1) Sea ice area fraction"
$tools_dir/grib_set -s discipline=10,parameterCategory=2,parameterNumber=0 $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

$tools_dir/grib_set -s discipline=10,parameterCategory=2,parameterNumber=0 $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

$tools_dir/grib_set -s paramId=$PID $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
compare_expected_with_actual "10 2 0" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`"

$tools_dir/grib_set -s paramId=$PID $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
compare_expected_with_actual "10 2 0" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`" 


# Sea surface temp
##################
PID=34
EXPECT="$PID sst K Sea surface temperature"
$tools_dir/grib_set -s discipline=10,parameterCategory=3,parameterNumber=0 $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

$tools_dir/grib_set -s discipline=10,parameterCategory=3,parameterNumber=0 $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

$tools_dir/grib_set -s paramId=$PID $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
compare_expected_with_actual "10 3 0" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`"


# Surface solar radiation downwards
# PDTN must have key "typeOfStatisticalProcessing". So change stepType which
# sets PDTN to 8
###########################
PID=169
EXPECT="$PID ssrd J m**-2 Surface short-wave (solar) radiation downwards"
KEYS1="stepType=accum,discipline=0,parameterCategory=4,parameterNumber=7"
KEYS2="typeOfFirstFixedSurface=1,typeOfStatisticalProcessing=1"

$tools_dir/grib_set -s $KEYS1,$KEYS2 $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
$tools_dir/grib_set -s stepType=accum,paramId=$PID $sample_ecmf $temp
res=`$tools_dir/grib_get -p paramId,shortName,units,name $temp`
[ "$res" = "$EXPECT" ]
res=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`
[ "$res" = "0 4 7" ]

$tools_dir/grib_set -s $KEYS1,$KEYS2 $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
$tools_dir/grib_set -s stepType=accum,paramId=$PID $sample_s2s $temp
res=`$tools_dir/grib_get -p paramId,shortName,units,name $temp`
[ "$res" = "$EXPECT" ]
res=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`
[ "$res" = "0 4 7" ]



# Surface thermal radiation downwards
# PDTN must have key "typeOfStatisticalProcessing". So change stepType which
# sets PDTN to 8
###########################
PID=175
EXPECT="$PID strd J m**-2 Surface long-wave (thermal) radiation downwards"
KEYS1="stepType=accum,discipline=0,parameterCategory=5,parameterNumber=3"
KEYS2="typeOfFirstFixedSurface=1,typeOfStatisticalProcessing=1"

$tools_dir/grib_set -s $KEYS1,$KEYS2 $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
$tools_dir/grib_set -s stepType=accum,paramId=$PID $sample_ecmf $temp
res=`$tools_dir/grib_get -p paramId,shortName,units,name $temp`
[ "$res" = "$EXPECT" ]
res=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`
[ "$res" = "0 5 3" ]

$tools_dir/grib_set -s $KEYS1,$KEYS2 $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
$tools_dir/grib_set -s stepType=accum,paramId=$PID $sample_s2s $temp
res=`$tools_dir/grib_get -p paramId,shortName,units,name $temp`
[ "$res" = "$EXPECT" ]
res=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`
[ "$res" = "0 5 3" ]




# Convective precipitation
# PDTN must have key "typeOfStatisticalProcessing". So change stepType which
# sets PDTN to 8
###########################
PID=228143
EXPECT="$PID cp kg m**-2 Convective precipitation"
KEYS1="stepType=accum,discipline=0,parameterCategory=1,parameterNumber=37"
KEYS2="typeOfFirstFixedSurface=1,typeOfStatisticalProcessing=1"

$tools_dir/grib_set -s $KEYS1,$KEYS2 $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
$tools_dir/grib_set -s stepType=accum,paramId=$PID $sample_ecmf $temp
res=`$tools_dir/grib_get -p paramId,shortName,units,name $temp`
[ "$res" = "$EXPECT" ]
res=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`
[ "$res" = "0 1 37" ]

$tools_dir/grib_set -s $KEYS1,$KEYS2 $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
$tools_dir/grib_set -s stepType=accum,paramId=$PID $sample_s2s $temp
res=`$tools_dir/grib_get -p paramId,shortName,units,name $temp`
[ "$res" = "$EXPECT" ]
res=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`
[ "$res" = "0 1 37" ]


# Snow Density
################
PID=33
EXPECT="$PID rsn kg m**-3 Snow density"
$tools_dir/grib_set -s discipline=0,parameterCategory=1,parameterNumber=61 $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

$tools_dir/grib_set -s discipline=0,parameterCategory=1,parameterNumber=61 $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

$tools_dir/grib_set -s paramId=$PID $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
compare_expected_with_actual  "0 1 61" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`"


# Snow Albedo
################
PID=228032
EXPECT="$PID asn % Snow albedo"
$tools_dir/grib_set -s discipline=0,parameterCategory=19,parameterNumber=19 $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

$tools_dir/grib_set -s discipline=0,parameterCategory=19,parameterNumber=19 $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

$tools_dir/grib_set -s paramId=$PID $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
compare_expected_with_actual "0 19 19" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`"

$tools_dir/grib_set -s paramId=$PID $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
compare_expected_with_actual "0 19 19" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`"


# Soil Type
################
PID=43
EXPECT="$PID slt (Code table 4.213) Soil type"
$tools_dir/grib_set -s discipline=2,parameterCategory=3,parameterNumber=0 $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`" 

$tools_dir/grib_set -s discipline=2,parameterCategory=3,parameterNumber=0 $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`" 

$tools_dir/grib_set -s paramId=$PID $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

compare_expected_with_actual "2 3 0" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`"

# Eastward turbulent surface stress
####################################
#PID=180
#EXPECT="$PID ewss N m**-2 s Eastward turbulent surface stress"
#$tools_dir/grib_set -s stepType=accum,discipline=0,parameterCategory=2,parameterNumber=38 $sample_s2s $temp
#compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
#
#$tools_dir/grib_set -s stepType=accum,discipline=0,parameterCategory=2,parameterNumber=38 $sample_ecmf $temp
#compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
#
#$tools_dir/grib_set -s stepType=accum,paramId=$PID $sample_ecmf $temp
#compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
#
#$tools_dir/grib_set -s stepType=accum,paramId=$PID $sample_s2s $temp
#compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
#
#compare_expected_with_actual "0 2 38" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`"


# Northward turbulent surface stress
####################################
#PID=181
#EXPECT="$PID nsss N m**-2 s Northward turbulent surface stress"
#$tools_dir/grib_set -s stepType=accum,discipline=0,parameterCategory=2,parameterNumber=37 $sample_s2s $temp
#compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
#
#$tools_dir/grib_set -s stepType=accum,discipline=0,parameterCategory=2,parameterNumber=37 $sample_ecmf $temp
#compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
#
#$tools_dir/grib_set -s stepType=accum,paramId=$PID $sample_ecmf $temp
#compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
#compare_expected_with_actual "0 2 37" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`"
#
#$tools_dir/grib_set -s stepType=accum,paramId=$PID $sample_s2s $temp
#compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
#compare_expected_with_actual "0 2 37" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`"

# Water runoff and drainage
###############################
PID=228205
EXPECT="$PID ro kg m**-2 Water runoff and drainage"
$tools_dir/grib_set -s discipline=2,parameterCategory=0,parameterNumber=33 $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

$tools_dir/grib_set -s discipline=2,parameterCategory=0,parameterNumber=33 $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

$tools_dir/grib_set -s paramId=$PID $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

compare_expected_with_actual "2 0 33" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`"


# Surface water runoff
############################
PID=174008
EXPECT="$PID sro kg m**-2 Surface runoff"
$tools_dir/grib_set -s discipline=2,parameterCategory=0,parameterNumber=34 $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

$tools_dir/grib_set -s discipline=2,parameterCategory=0,parameterNumber=34 $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"

$tools_dir/grib_set -s paramId=$PID $sample_s2s $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
compare_expected_with_actual "2 0 34" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`"

$tools_dir/grib_set -s paramId=$PID $sample_ecmf $temp
compare_expected_with_actual "$EXPECT" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`"
compare_expected_with_actual "2 0 34" "`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`"


# Soil moisture top 20 cm
##########################
PID=228086
KEYS1="stepType=avg,discipline=2,parameterCategory=0,parameterNumber=22"
KEYS2="typeOfFirstFixedSurface=106,typeOfSecondFixedSurface=106"
KEYS3="scaleFactorOfFirstFixedSurface=0,scaledValueOfFirstFixedSurface=0"
KEYS4="scaleFactorOfSecondFixedSurface=1,scaledValueOfSecondFixedSurface=2"

$tools_dir/grib_set -s $KEYS1,$KEYS2,$KEYS3,$KEYS4 $sample_s2s $temp
compare_expected_with_actual "$PID sm20 kg m**-3 Soil moisture top 20 cm" "`$tools_dir/grib_get -p paramId,shortName,units,name $temp`" 

$tools_dir/grib_set -s paramId=$PID $sample_s2s $temp
res=`$tools_dir/grib_get -p paramId,shortName,units,name $temp`
[ "$res" = "$PID sm20 kg m**-3 Soil moisture top 20 cm" ]
res=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`


# Soil moisture top 100 cm
##########################
PID=228087
KEYS1="stepType=avg,discipline=2,parameterCategory=0,parameterNumber=22"
KEYS2="typeOfFirstFixedSurface=106,typeOfSecondFixedSurface=106"
KEYS3="scaleFactorOfFirstFixedSurface=0,scaledValueOfFirstFixedSurface=0"
KEYS4="scaleFactorOfSecondFixedSurface=1,scaledValueOfSecondFixedSurface=10"

$tools_dir/grib_set -s $KEYS1,$KEYS2,$KEYS3,$KEYS4 $sample_s2s $temp
res=`$tools_dir/grib_get -p paramId,shortName,units,name $temp`
[ "$res" = "$PID sm100 kg m**-3 Soil moisture top 100 cm" ]

$tools_dir/grib_set -s paramId=$PID $sample_s2s $temp
res=`$tools_dir/grib_get -p paramId,shortName,units,name $temp`
[ "$res" = "$PID sm100 kg m**-3 Soil moisture top 100 cm" ]
res=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`


# Clean up
rm -f $temp $sample_s2s
