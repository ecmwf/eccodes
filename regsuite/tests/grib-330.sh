#!/bin/sh

# DESCRIPTION: Access the long description name of  a producer centre

# Always source the include script
. ./include

temp=$TMPDIR/temp.GRIB-330.grib
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

result=`$tools_dir/grib_get -p centreDescription $sample1`
[ "$result" = "European Centre for Medium-Range Weather Forecasts" ]

result=`$tools_dir/grib_get -p centreDescription $sample2`
[ "$result" = "European Centre for Medium-Range Weather Forecasts" ]

# Change the centre
$tools_dir/grib_set -s centre=lfpw $sample1 $temp
result=`$tools_dir/grib_get -p centreDescription $temp`
[ "$result" = "French Weather Service - Toulouse" ]

rm -f $temp
