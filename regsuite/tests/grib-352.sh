#!/bin/sh

# DESCRIPTION: GRIB-372 Some surface data in GRIB Edition 2 appear to have mars.levelist..

# Always source the include script
. ./include

temp=$TMPDIR/temp.GRIB-372.budg
sample=$samples_dir/budg.tmpl

result=`$tools_dir/grib_get -p stepRangeInHours $sample`
[ "$result" = "6" ]

$tools_dir/grib_set -s stepType=max,startStep=12,endStep=24 $sample $temp
result=`$tools_dir/grib_get -p stepRangeInHours $temp`
[ "$result" = "12-24" ]

rm -f $temp
