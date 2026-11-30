#!/bin/sh

# DESCRIPTION: GRIB-349 Some GRIB1 parameters from table 2 version 131 appear to be WMO

# Always source the include script
. ./include

temp=$TMPDIR/temp.GRIB-349.grib1
sample=$samples_dir/GRIB1.tmpl
french=$TMPDIR/french.GRIB-349.grib1.tmpl

testp()
{
	pid=$1

	set +e
	# This should fail since the param is no longer WMO
	# and will only work on ECMF data
	$tools_dir/grib_set -s paramId=$pid $french $temp 2>/dev/null
	status=$?
	set -e
	[ $status != 0 ]
	
	# Change to using the ECMF one. This should work
	$tools_dir/grib_set -s paramId=$pid $sample $temp
}

# Prepare a non-ECMF grib
$tools_dir/grib_set -s centre=lfpw $sample $french

testp 131089
testp 131090
testp 131091
testp 131092
testp 131093
testp 131094
testp 131095
testp 131096
testp 131097
testp 211015

rm -f $french $temp
