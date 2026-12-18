#!/bin/sh

# DESCRIPTION: GRIB-941 grib2 angles rounding

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=941
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.${my_ID}.grib2

angleInDegrees=130.9989
angleInMicroDegrees=130998900

files="GRIB2.tmpl regular_gg_pl_grib2.tmpl reduced_gg_pl_320_grib2.tmpl"
for f in $files; do
  f=$samples_dir/$f
  $tools_dir/grib_set -s longitudeOfFirstGridPointInDegrees=$angleInDegrees $f $temp
  grib_check_key_equals $temp longitudeOfFirstGridPoint $angleInMicroDegrees
done

input=$samples_dir/polar_stereographic_sfc_grib2.tmpl
$tools_dir/grib_set -s  latitudeOfFirstGridPointInDegrees=30.9989 $input $temp
grib_check_key_equals $temp latitudeOfFirstGridPoint 30998900

###############################
rm -f $temp
