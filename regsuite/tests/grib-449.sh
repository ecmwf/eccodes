#!/bin/sh

# DESCRIPTION: GRIB-449: swapScanningY=1 truncates latitude first and last points

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=449
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

input=${my_data}/fic_QNH_V2.grib2
temp=$TMPDIR/temp.$my_ID.grib2

KEYS="jScansPositively,latitudeOfFirstGridPointInDegrees,latitudeOfLastGridPointInDegrees"

# First check what we got
res=`$tools_dir/grib_get -p $KEYS $input`
[ "$res" = "0 58.5 36.5" ]

# Now change y-scanning direction and print
res=`$tools_dir/grib_get -s swapScanningY=1 -p $KEYS $input`
[ "$res" = "1 36.5 58.5" ]

$tools_dir/grib_set -s swapScanningY=1 $input $temp
res=`$tools_dir/grib_get -p $KEYS $temp`
[ "$res" = "1 36.5 58.5" ]


# Clean up
rm -f $temp
