#!/bin/sh

# DESCRIPTION: GRIB-480: GRIB edition 1: Incorrect parameter names/units

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=480
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.grib
sample1_tmp=$TMPDIR/sample.$my_ID.grib1
sample2_tmp=$TMPDIR/sample.$my_ID.grib2

$tools_dir/grib_set -s centre=250 $samples_dir/GRIB1.tmpl $sample1_tmp
$tools_dir/grib_set -s centre=250 $samples_dir/GRIB2.tmpl $sample2_tmp

check()
{
   edition=$1
   what=$2
   paramID=$3
   expected=$4
   
   theSample=$sample1_tmp
   if [ "$edition" = "grib2" ]; then
      theSample=$sample2_tmp
   fi
   $tools_dir/grib_set -s paramId=$paramID $theSample $temp
   result=`$tools_dir/grib_get -p $what $temp`
   [ "$result" = "$expected" ]
}

############################################################
# Name changes
check grib1 name 3091 "Ice cover (1=ice, 0=no ice)"
check grib1 name 3107 "Primary wave direction"
check grib1 name 3108 "Primary wave mean period"
check grib1 name 3110 "Secondary wave mean period"

# Radiation flux units
check grib1 units 3111 "W m**-2"
check grib2 units 3111 "W m**-2"

check grib1 units 3112 "W m**-2"
check grib1 units 3113 "W m**-2"
check grib1 units 3114 "W m**-2"
check grib1 units 3115 "W m**-2"
check grib1 units 3116 "W m**-2"

check grib1 units 3117 "W m**-2"
check grib2 units 3117 "W m**-2"

check grib1 units 3120 "W m**-3 sr**-1"
check grib2 units 3120 "W m**-3 sr**-1"

check grib1 units 3053 "kg kg**-1"

check grib1 units 3066 "m"
check grib2 units 3066 "m"

# Convective cloud cover
#############################
PID=3072
CODE=72
EXPECT="$PID Convective cloud cover %"
$tools_dir/grib_set -s paramId=$PID $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]

$tools_dir/grib_set -s table2Version=3,indicatorOfParameter=$CODE $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]

# Low cloud cover
#############################
PID=3073
CODE=73
EXPECT="$PID Low cloud cover %"
$tools_dir/grib_set -s paramId=$PID $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]

$tools_dir/grib_set -s table2Version=3,indicatorOfParameter=$CODE $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]


# Medium cloud cover
#############################
PID=3074
CODE=74
EXPECT="$PID Medium cloud cover %"
$tools_dir/grib_set -s paramId=$PID $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]

$tools_dir/grib_set -s table2Version=3,indicatorOfParameter=$CODE $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]


# High cloud cover
#############################
PID=3075
CODE=75
EXPECT="$PID High cloud cover %"
$tools_dir/grib_set -s paramId=$PID $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]

$tools_dir/grib_set -s table2Version=3,indicatorOfParameter=$CODE $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]


# Convective snow
#############################
PID=260011
CODE=78
EXPECT="$PID Convective snow kg m**-2"
$tools_dir/grib_set -s paramId=$PID $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]

$tools_dir/grib_set -s table2Version=3,indicatorOfParameter=$CODE $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]
$tools_dir/grib_set -s paramId=$PID $sample2_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]


# Large scale snow
#############################
PID=3079
CODE=79
EXPECT="$PID Large scale snow kg m**-2"
$tools_dir/grib_set -s paramId=$PID $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]

$tools_dir/grib_set -s table2Version=3,indicatorOfParameter=$CODE $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]


# Albedo
#############################
PID=260509
CODE=84
EXPECT="$PID Forecast albedo %"
$tools_dir/grib_set -s paramId=$PID $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]

$tools_dir/grib_set -s table2Version=3,indicatorOfParameter=$CODE $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]
$tools_dir/grib_set -s paramId=$PID $sample2_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]



# Vegetation fraction
#############################
PID=160199
CODE=87
EXPECT="$PID Percentage of vegetation %"
$tools_dir/grib_set -s paramId=$PID $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]

$tools_dir/grib_set -s table2Version=3,indicatorOfParameter=$CODE $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "$EXPECT" ]


# Snow depth
#############################
$tools_dir/grib_set -s paramId=3066 $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "3066 Snow depth m" ]

$tools_dir/grib_set -s table2Version=3,indicatorOfParameter=66 $sample1_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "3066 Snow depth m" ]
$tools_dir/grib_set -s paramId=3066 $sample2_tmp $temp
res=`$tools_dir/grib_get -p paramId,name,units $temp`
[ "$res" = "3066 Snow depth m" ]



# Clean up
rm -f $temp $sample1_tmp $sample2_tmp
