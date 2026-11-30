#!/bin/sh

# DESCRIPTION: GRIB-307 New UKMO Table 174 parameters for EURO4M Archiving

# Always source the include script
. ./include

temp=$TMPDIR/temp.GRIB-307.grib1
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

#     paramID  shortName  name                                   units
testp 174186   vlca       "Very low cloud amount"                "(0 - 1)"
testp 174142   lsrrate    "Large scale rainfall rate"            "kg m**-2 s**-1"
testp 174240   lsfrate    "Large scale snowfall rate"            "kg m**-2 s**-1"
testp 174143   crfrate    "Convective rainfall rate"             "kg m**-2 s**-1"
testp 174239   csfrate    "Convective snowfall rate"             "kg m**-2 s**-1"
testp 174052   rhum       "Relative humidity at 1.5m"            "kg kg**-1"
testp 174025   vis15      "Visibility at 1.5m"                   "m"
testp 174248   tccro      "Total cloud amount - random overlap"  "(0 - 1)"
testp 174010   sswcsdown  "Clear-sky (II) down surface sw flux"  "W m**-2"
testp 174013   sswcsup    "Clear-sky (II) up surface sw flux"    "W m**-2"
testp 174249   tcclwr     "Total cloud amount in lw radiation"   "(0 - 1)"

testp 174051   mx15t      "Maximum temperature at 1.5m since previous post-processing" "K"
testp 174050   mn15t      "Minimum temperature at 1.5m since previous post-processing" "K"
testp 174116   swrsurf    "Short wave radiation flux at surface"                       "J m**-2"
testp 174117   swrtop     "Short wave radiation flux at top of atmosphere"             "J m**-2"
testp 174137   tcwvap     "Total column water vapour"                                  "kg m**-2"

rm -f $temp
