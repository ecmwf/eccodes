#!/bin/sh

# DESCRIPTION: GRIB-333 new wave model parameters

# Always source the include script
. ./include

temp=$TMPDIR/temp.GRIB-333.grib1
sample1=$samples_dir/GRIB1.tmpl

testp()
{
	pid=$1
	shortName=$2
	name=$3
	units=$4
	expected="$name $units $pid $shortName"

	$tools_dir/grib_set -s paramId=$pid $sample1 $temp
	result=`$tools_dir/grib_get -p name,units,paramId,shortName $temp`
	[ "$result" = "$expected" ]

	$tools_dir/grib_set -s shortName=$shortName $sample1 $temp
	result=`$tools_dir/grib_get -p name,units,paramId,shortName $temp`
	[ "$result" = "$expected" ]
	
	# Check file grib1/2.98.174.table is OK
	# Unfortunately for params whose name has parentheses, grib_dump doesnt print all of it!!
	# Cut the name up to the first paren
	name=`echo "$name" | cut -d'(' -f1`
	$tools_dir/grib_dump -O $temp | grep -q "indicatorOfParameter = .*$name"
}

#       paramID  shortName  name                                                units
testp   140080    wx1      "Wave experimental parameter 1"                      "~"
testp   140081    wx2      "Wave experimental parameter 2"                      "~"
testp   140082    wx3      "Wave experimental parameter 3"                      "~"
testp   140083    wx4      "Wave experimental parameter 4"                      "~"
testp   140084    wx5      "Wave experimental parameter 5"                      "~"
testp   140121    swh1     "Significant wave height of first swell partition"   "m"
testp   140122    mwd1     "Mean wave direction of first swell partition"       "degrees"
testp   140123    mwp1     "Mean wave period of first swell partition"          "s"
testp   140124    swh2     "Significant wave height of second swell partition"  "m"
testp   140125    mwd2     "Mean wave direction of second swell partition"      "degrees"
testp   140126    mwp2     "Mean wave period of second swell partition"         "s"
testp   140127    swh3     "Significant wave height of third swell partition"   "m"
testp   140128    mwd3     "Mean wave direction of third swell partition"       "degrees"
testp   140129    mwp3     "Mean wave period of third swell partition"          "s"
testp   140208    wstar    "Free convective velocity over the oceans"           "m s**-1"
testp   140209    rhoao    "Air density over the oceans"                        "kg m**-3"
testp   140210    mswsi    "Mean square wave strain in sea ice"                 "~" 


rm -f $temp
