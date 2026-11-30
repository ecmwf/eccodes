#!/bin/sh

# DESCRIPTION: GRIB edition 1: getting/setting stepType

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=StepType
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

ecmwf_grib=$my_data/reduced_gaussian_model_level.grib1

temp=$TMPDIR/temp1.steptype.grib1
other_grib=$TMPDIR/temp.other.grib1

# Create grib1 file for another centre
$tools_dir/grib_set -s centre=250 $ecmwf_grib $other_grib


# ECMWF files
################
$tools_dir/grib_set -s stepType=instant $ecmwf_grib $temp
grib_check_key_equals $temp timeRangeIndicator 0

$tools_dir/grib_set -s stepType=accum $ecmwf_grib $temp
grib_check_key_equals $temp timeRangeIndicator 4

$tools_dir/grib_set -s stepType=min $ecmwf_grib $temp
grib_check_key_equals $temp centre,timeRangeIndicator "ecmf 2"

$tools_dir/grib_set -s stepType=max $ecmwf_grib $temp
grib_check_key_equals $temp centre,timeRangeIndicator "ecmf 2"

$tools_dir/grib_set -s timeRangeIndicator=113 $ecmwf_grib $temp
grib_check_key_equals $temp stepType avgfc

$tools_dir/grib_set -s timeRangeIndicator=4 $ecmwf_grib $temp
grib_check_key_equals $temp stepType accum

# Other centre
##################
grib_check_key_equals $other_grib timeRangeIndicator 0

$tools_dir/grib_set -s stepType=instant $other_grib $temp
grib_check_key_equals $temp timeRangeIndicator 0

$tools_dir/grib_set -s stepType=accum $other_grib $temp
grib_check_key_equals $temp timeRangeIndicator 4

# What should min and max do for other centres?
# It should NOT change the centre to ECMWF!! and leave the TRI the same
#$tools_dir/grib_set -s stepType=min $other_grib $temp
#grib_check_key_equals $temp centre,timeRangeIndicator "cosmo 0"
#$tools_dir/grib_set -s stepType=max $other_grib $temp
#grib_check_key_equals $temp centre,timeRangeIndicator "cosmo 0"

# Implement previous behaviour: we always set centre to ecmf if you
# use min and max!
$tools_dir/grib_set -s stepType=min $other_grib $temp
grib_check_key_equals $temp centre,timeRangeIndicator "ecmf 2"
$tools_dir/grib_set -s stepType=max $other_grib $temp
grib_check_key_equals $temp centre,timeRangeIndicator "ecmf 2"


$tools_dir/grib_set -s timeRangeIndicator=113 $other_grib $temp
grib_check_key_equals $temp stepType avgfc

$tools_dir/grib_set -s timeRangeIndicator=4 $other_grib $temp
grib_check_key_equals $temp stepType accum

rm -f $temp $other_grib

