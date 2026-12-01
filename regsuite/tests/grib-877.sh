#!/bin/sh

# DESCRIPTION: GRIB-877: GRIB2 sunshine duration coding
# DISABLED: disabled in the original regression suite

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=877
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.$my_ID.grib
sample2=$samples_dir/GRIB2.tmpl

##########################################################
##########################################################

$tools_dir/grib_set -s centre=255,discipline=0,parameterCategory=6,parameterNumber=33 $sample2 $temp
grib_check_key_equals $temp "paramId,shortName,units,name" "189 sund s Sunshine duration"

rm -f $temp
