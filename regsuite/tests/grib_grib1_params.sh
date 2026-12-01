#!/bin/sh

# DESCRIPTION: GRIB edition 1 parameters with paramId > 254000

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB1_params
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$my_ID.grib

# Currently several parameters have their paramId > 254000 but their table2Version < 254!
# Normally paramId of xxxyyy means mars.param is yyy.xxx (indicatorOfParameter.table2Version)
# But these 2 keys are only 1 byte so cannot go beyond 255

# Set low-level keys and check paramId
# --------------------------------------
$tools_dir/grib_set -s table2Version=228,indicatorOfParameter=109 $sample1 $temp
grib_check_key_equals $temp paramId 260109

$tools_dir/grib_set -s table2Version=228,indicatorOfParameter=121 $sample1 $temp
grib_check_key_equals $temp paramId 260121

$tools_dir/grib_set -s table2Version=228,indicatorOfParameter=123 $sample1 $temp
grib_check_key_equals $temp paramId 260123

$tools_dir/grib_set -s table2Version=254,indicatorOfParameter=048 $sample1 $temp
grib_check_key_equals $temp paramId 260048


# Now in reverse
# -----------------
$tools_dir/grib_set -s paramId=260109 $sample1 $temp
grib_check_key_equals $temp table2Version,indicatorOfParameter '228 109'

$tools_dir/grib_set -s paramId=260121 $sample1 $temp
grib_check_key_equals $temp table2Version,indicatorOfParameter '228 121'

$tools_dir/grib_set -s paramId=260123 $sample1 $temp
grib_check_key_equals $temp table2Version,indicatorOfParameter '228 123'

$tools_dir/grib_set -s paramId=260048 $sample1 $temp
grib_check_key_equals $temp table2Version,indicatorOfParameter '254 48'


### Clean up
rm -f $temp
