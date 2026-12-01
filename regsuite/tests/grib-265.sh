#!/bin/sh

# DESCRIPTION: GRIB Table 210 definitions

# Always source the include script
. ./include

temp=$TMPDIR/temp.GRIB-265.grib

# GRIB 1 and 2: params 210079, 210097 and 211097
##########################################################################
editions="1 2"
for ed in $editions;do

	# Changed param: Wildfire fraction of area observed
	sample=$samples_dir/GRIB${ed}.tmpl
	$tools_dir/grib_set -s paramId=210097 $sample $temp
	result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
	[ "$result" = "210097 offire Wildfire fraction of area observed" ]

	$tools_dir/grib_set -s shortName=offire $sample $temp
	result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
	[ "$result" = "210097 offire Wildfire fraction of area observed" ]

	if [ $ed = 2 ]; then
		$tools_dir/grib_set -s discipline=192,parameterCategory=210,parameterNumber=97 $sample $temp
	else
		$tools_dir/grib_set -s table2Version=210,indicatorOfParameter=97 $sample $temp
	fi
	result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
	[ "$result" = "210097 offire Wildfire fraction of area observed" ]

	# The equivalent 'difference' param
	$tools_dir/grib_set -s paramId=211097 $sample $temp
	result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
	[ "$result" = "211097 offirediff Wildfire fraction of area observed" ]

	$tools_dir/grib_set -s shortName=offirediff $sample $temp
	result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
	[ "$result" = "211097 offirediff Wildfire fraction of area observed" ]

	if [ $ed = 2 ]; then
		$tools_dir/grib_set -s discipline=192,parameterCategory=211,parameterNumber=97 $sample $temp
	else
		$tools_dir/grib_set -s table2Version=211,indicatorOfParameter=97 $sample $temp
	fi
	result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
	[ "$result" = "211097 offirediff Wildfire fraction of area observed" ]

	# New param 210079: Wildfire viewing angle of observation
	$tools_dir/grib_set -s paramId=210079 $sample $temp
	result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
	[ "$result" = "210079 vafire Wildfire viewing angle of observation" ]

	$tools_dir/grib_set -s shortName=vafire $sample $temp
	result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
	[ "$result" = "210079 vafire Wildfire viewing angle of observation" ]

	if [ $ed = 2 ]; then
		$tools_dir/grib_set -s discipline=192,parameterCategory=210,parameterNumber=79 $sample $temp
	else
		$tools_dir/grib_set -s table2Version=210,indicatorOfParameter=79 $sample $temp
	fi
	result=`$tools_dir/grib_get -p paramId,shortName,name $temp`
	[ "$result" = "210079 vafire Wildfire viewing angle of observation" ]

done

rm -f $temp
