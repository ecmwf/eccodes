#!/bin/sh

# DESCRIPTION: GRIB-374 Rename parameter 10fg

# Always source the include script
. ./include

temp1=$TMPDIR/temp1.374.grib
temp2=$TMPDIR/temp2.374.grib
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

testp()
{
    pid=$1
    name=$2

    $tools_dir/grib_set -s paramId=$pid $sample1 $temp1
    result=`$tools_dir/grib_get -p name $temp1`
    [ "$result" = "$name" ]

    $tools_dir/grib_set -s productionStatusOfProcessedData=8 $sample2 $temp1
    $tools_dir/grib_set -s stepType=accum,paramId=$pid $temp1 $temp2
    result=`$tools_dir/grib_get -p name $temp2`
    [ "$result" = "$name" ]
}

#       paramID  name
testp   49       "Maximum 10 metre wind gust since previous post-processing"

rm -f $temp1 $temp2

