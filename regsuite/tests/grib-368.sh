#!/bin/sh


# DESCRIPTION: GRIB-368 grib_dump should support the "-s" switch

# Always source the include script
. ./include


# Point to where the data is to be found and the reference files
this_test=GRIB-368
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$this_test.grib2
dump=$TMPDIR/temp.$this_test.dump

$tools_dir/grib_set -s \
  unitOfTimeRange=13,P2=1,timeRangeIndicator=4,yearOfCentury=13,month=5,day=8,hour=0 \
$sample1 $temp

# step units of 0 means minutes
$tools_dir/grib_ls -s stepUnits=0 $temp > /dev/null

# grib_dump should support the "-s" switch
$tools_dir/grib_dump -s stepUnits=0 $temp > $dump 2>/dev/null
grep -q "stepRange = 0-15;" $dump
grep -q "endStep = 15;"     $dump

# Clean up
rm -f $temp $dump
