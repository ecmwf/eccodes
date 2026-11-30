#!/bin/sh

# DESCRIPTION: GRIB-74 Assertion when trying to encode the level information of some cloud cover fields

# Always source the include script
. ./include

this_test=GRIB-74
temp=$TMPDIR/x.$this_test.grib2
sample2=$samples_dir/GRIB2.tmpl

#######################################
# GRIB-74 Assert on Setting TypeOf2ndFixedSurface
# This should not crash anymore
$tools_dir/grib_set -s \
typeOfFirstFixedSurface=100,\
scaleFactorOfFirstFixedSurface=-2,\
scaledValueOfFirstFixedSurface=400,\
typeOfSecondFixedSurface=100 \
$sample2 $temp > /dev/null


$tools_dir/grib_set -s typeOfSecondFixedSurface=100,typeOfFirstFixedSurface=100 $sample2 $temp
$tools_dir/grib_set -s typeOfFirstFixedSurface=101,typeOfSecondFixedSurface=101 $sample2 $temp
$tools_dir/grib_set -s typeOfFirstFixedSurface=100,typeOfSecondFixedSurface=101 $sample2 $temp

$tools_dir/grib_set -s \
typeOfFirstFixedSurface=100,scaleFactorOfFirstFixedSurface=-2,\
scaledValueOfFirstFixedSurface=400,typeOfSecondFixedSurface=101 \
$sample2 $temp > /dev/null

$tools_dir/grib_set -s \
typeOfFirstFixedSurface=100,scaleFactorOfFirstFixedSurface=-2,\
scaledValueOfFirstFixedSurface=400,typeOfSecondFixedSurface=100 \
$sample2 $temp > /dev/null

# Now do the 2nd sfc before 1st
$tools_dir/grib_set -s \
typeOfSecondFixedSurface=100,\
scaleFactorOfSecondFixedSurface=-2,\
scaledValueOfSecondFixedSurface=800,\
typeOfFirstFixedSurface=100,\
scaleFactorOfFirstFixedSurface=-2,\
scaledValueOfFirstFixedSurface=400 \
$sample2 $temp > /dev/null

set `$tools_dir/grib_get -p typeOfSecondFixedSurface:l $temp`
[ "$1" = "100" ]
set `$tools_dir/grib_get -p typeOfFirstFixedSurface:l $temp`
[ "$1" = "100" ]

# Because the output has a dash in it i.e. -ve number, we cannot use 'set'
# Have to use:
#  set -- `$tools_dir/grib_get -p scaleFactorOfFirstFixedSurface $temp`
#

scaleFactor1=`$tools_dir/grib_get -p scaleFactorOfFirstFixedSurface $temp`
[ "$scaleFactor1" = "-2" ]
set `$tools_dir/grib_get -p scaledValueOfFirstFixedSurface $temp`
[ "$1" = "400" ]

scaleFactor2=`$tools_dir/grib_get -p scaleFactorOfSecondFixedSurface $temp`
[ "$scaleFactor2" = "-2" ]
set `$tools_dir/grib_get -p scaledValueOfSecondFixedSurface $temp`
[ "$1" = "800" ]


rm -f $temp

