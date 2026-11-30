#!/bin/sh

# DESCRIPTION: GRIB-23 wrong value for longitudeOfSouthernPole

# Always source the include script
. ./include

temp=$TMPDIR/temp.23.grib
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# This should fail. Key year is unsigned
rm -f $temp

set +e
$tools_dir/grib_set -s scaledValueOfFirstFixedSurface=-111 $sample2 $temp 2>/dev/null
status=$?
set -e

# Check command failed and no output produced
[ $status != 0 ]
[ ! -f "$temp" ]

