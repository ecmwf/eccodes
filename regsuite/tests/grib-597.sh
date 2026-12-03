#!/bin/sh

# DESCRIPTION: GRIB-597: Provide edition independent keys to query shape of the earth

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=597
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

temp=$TMPDIR/temp.$my_ID
rm -f $temp

grib_check_key_equals $sample1 earthIsOblate 0
grib_check_key_equals $sample2 earthIsOblate 0

# Create some oblate spheroids
${tools_dir}/grib_set -s earthIsOblate=1 $sample1 $temp
grib_check_key_equals $temp earthMajorAxisInMetres 6378160
grib_check_key_equals $temp earthMinorAxisInMetres 6356775

for soe in 2 4 5 9; do
  ${tools_dir}/grib_set -s shapeOfTheEarth=$soe $sample2 $temp
  grib_check_key_equals $temp earthIsOblate 1
  ${tools_dir}/grib_get -p earthMajorAxisInMetres,earthMinorAxisInMetres $temp>/dev/null
done

rm -f $temp
