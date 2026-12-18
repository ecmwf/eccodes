#!/bin/sh

# DESCRIPTION: Parameters: Variable resolution params cdirvar and fdirvar

# Always source the include script
. ./include

temp=$TMPDIR/temp.GRIB-270.grib
sample1=$samples_dir/GRIB1.tmpl

#
## GRIB 1
#
$tools_dir/grib_set -s paramId=230021 $sample1 $temp
result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
[ "$result" = "230021 fdirvar Total sky direct solar radiation at surface (variable resolution)" ]

$tools_dir/grib_set -s paramId=230022 $sample1 $temp
result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
[ "$result" = "230022 cdirvar Clear-sky direct solar radiation at surface (variable resolution)" ]

$tools_dir/grib_set -s shortName=fdirvar $sample1 $temp
result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
[ "$result" = "230021 fdirvar Total sky direct solar radiation at surface (variable resolution)" ]

$tools_dir/grib_set -s shortName=cdirvar $sample1 $temp
result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
[ "$result" = "230022 cdirvar Clear-sky direct solar radiation at surface (variable resolution)" ]


rm -f $temp
