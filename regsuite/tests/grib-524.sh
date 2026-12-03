#!/bin/sh

# DESCRIPTION: GRIB-523: grib_get_data does not query the bitmap for missing values

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=524
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.$my_ID.grib1
sample1=$samples_dir/GRIB1.tmpl

# Test new stepTypes for our gribs. Make sure centre=ECMWF
grib_check_key_equals $sample1 centre ecmf

stepTypes="avgas avgad avgid"
for s in $stepTypes; do
   ${tools_dir}/grib_set -s stepType=$s $sample1 $tempGrib
   grib_check_key_equals $tempGrib stepType $s
done

rm -f $tempGrib
