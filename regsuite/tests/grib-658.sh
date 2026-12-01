#!/bin/sh

# DESCRIPTION: GRIB-658: Transverse Mercator template type

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=658
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.${my_ID}.grib2

# Put a float into the 'm' key
$tools_dir/grib_set -s \
gridType=transverse_mercator,scaleFactorAtReferencePoint=2.3011 \
$sample2 $temp

grib_check_key_equals $temp scaleFactorAtReferencePoint 2.3011


###############################
rm -f $temp
