#!/bin/sh

# Always source the include script
. ./include

this_test=EFAS
temp=$TMPDIR/temp.x.$this_test.grib2
sample2=$samples_dir/GRIB2.tmpl

#$tools_dir/grib_set -s paramId=240010 $sample2 $temp
#result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
#[ "$result" = "240010 240 flal Flood alert levels" ]

$tools_dir/grib_set -s paramId=240011 $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240011 2 chcross Cross sectional area of flow in channel" ]

$tools_dir/grib_set -s paramId=240012 $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240012 0 chside Side flow into river channel" ]

$tools_dir/grib_set -s paramId=240013 $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240013 0 dis Discharge from rivers or streams" ]

$tools_dir/grib_set -s paramId=240014 $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240014 0 rivsto River storage of water" ]

$tools_dir/grib_set -s paramId=240015 $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240015 0 fldsto Floodplain storage of water" ]

# $tools_dir/grib_set -s paramId=240016 $sample2 $temp
# result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
# [ "$result" = "240016 2 fldfrc Water fraction" ]

$tools_dir/grib_set -s shortName=dslr $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240017 191 dslr Days since last observation" ]

$tools_dir/grib_set -s shortName=frost $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240018 3 frost Frost index" ]

#$tools_dir/grib_set -s shortName=mxcq15d $sample2 $temp
#result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
#[ "$result" = "240019 240 mxcq15d Maximum discharge in 15 day forecast" ]

###
$tools_dir/grib_set -s shortName=woss $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240020 0 woss Depth of water on soil surface" ]

$tools_dir/grib_set -s shortName=tpups $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240021 0 tpups Upstream accumulated precipitation" ]

$tools_dir/grib_set -s shortName=smups $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240022 0 smups Upstream accumulated snow melt" ]

#$tools_dir/grib_set -s shortName=mxtp24h15d $sample2 $temp
#result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
#[ "$result" = "240023 240 mxtp24h15d Maximum rain in 24 hours over the 15 day forecast" ]

$tools_dir/grib_set -s shortName=gwus $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240028 0 gwus Groundwater upper storage" ]
$tools_dir/grib_set -s shortName=gwls $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240029 0 gwls Groundwater lower storage" ]

$tools_dir/grib_set -s shortName=sd_elev $sample2 $temp
result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
[ "$result" = "240026 3 sd_elev Snow depth at elevation bands" ]

#$tools_dir/grib_set -s shortName=acctp15d $sample2 $temp
#result=`$tools_dir/grib_get -p paramId,parameterCategory,shortName,name $temp`
#[ "$result" = "240027 240 acctp15d Accumulated precipitation over the 15 day forecast" ]


rm -f $temp
