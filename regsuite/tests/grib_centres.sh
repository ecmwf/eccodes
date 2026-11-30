#!/bin/sh

# DESCRIPTION: Centre codes and shortnames

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=centres
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.$my_ID.grib
sample1=$samples_dir/GRIB2.tmpl
sample2=$samples_dir/GRIB1.tmpl
editions="1 2"

check_centre()
{
   sample=$1
   code=$2
   abbr=$3
   ${tools_dir}/grib_set -s centre=$code $sample $tempGrib
   grib_check_key_equals $tempGrib centre   "$abbr"
   grib_check_key_equals $tempGrib centre:s "$abbr"

   ${tools_dir}/grib_set -s centre="$abbr" $sample $tempGrib
   grib_check_key_equals $tempGrib centre:l "$code"
}

for edition in $editions; do
  sample=$samples_dir/GRIB${edition}.tmpl

  # Code=04 -> Moscow RUMS
  check_centre $sample 4  rums
  
  # Code=24 -> Pretoria FAPR
  check_centre $sample 24 fapr
  
done

rm -f $tempGrib
