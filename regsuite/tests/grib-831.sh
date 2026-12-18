#!/bin/sh

# DESCRIPTION: GRIB-831: Add new wave parameter for KNMI

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=831
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$my_ID.grib
$tools_dir/grib_set -s paramId=140120 $sample $temp 2>/dev/null
grib_check_key_equals $temp "paramId,shortName,units" "140120 sh10 m"
grib_check_key_equals $temp "name" "Significant wave height of all waves with period larger than 10s"

# Clean up
rm -f $temp
