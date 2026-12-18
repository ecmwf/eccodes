#!/bin/sh

# DESCRIPTION: GRIB-1032: Add a new MARS class for YOPP

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-1032
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/gg_sfc_grib2.tmpl

for sample in $sample1 $sample2; do
  # Both the samples chosen have MARS labelling
  ${tools_dir}/grib_set -s marsClass=yp $sample $temp
  grib_check_key_equals $temp "mars.class,class,class:i" "yp yp 32"
done

rm -f $temp
