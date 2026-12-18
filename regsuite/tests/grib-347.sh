#!/bin/sh

# DESCRIPTION: GRIB-347 Incorrect unitsOfSecondFixedSurface and nameOfSecondFixedSurface

# Always source the include script
. ./include

sample=$samples_dir/GRIB2.tmpl
file1=$samples_dir/rotated_ll_pl_grib2.tmpl

first=`$tools_dir/grib_get -p typeOfFirstFixedSurface,nameOfFirstFixedSurface,unitsOfFirstFixedSurface $file1`
second=`$tools_dir/grib_get -p typeOfSecondFixedSurface,nameOfSecondFixedSurface,unitsOfSecondFixedSurface $file1`
[ "$first"  = "pl Isobaric surface Pa" ]
[ "$second" = "255 Missing unknown" ]

####
temp=$TMPDIR/temp.GRIB-347.grib2
$tools_dir/grib_set -s typeOfFirstFixedSurface=107,typeOfSecondFixedSurface=109 $sample $temp
first=`$tools_dir/grib_get -p typeOfFirstFixedSurface,nameOfFirstFixedSurface,unitsOfFirstFixedSurface $temp`
second=`$tools_dir/grib_get -p typeOfSecondFixedSurface,nameOfSecondFixedSurface,unitsOfSecondFixedSurface $temp`
[ "$first"  = "pt Isentropic (theta) level K" ]
[ "$second" = "109 Potential vorticity surface K m2 kg-1 s-1" ]

rm -f $temp
