#!/bin/sh

# DESCRIPTION: GRIB-536: Add GRIB samples for N=1280 Reduced Gaussian Grid

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=536
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


for edition in 1 2; do
   file=$samples_dir/reduced_gg_pl_1280_grib$edition.tmpl
   nump=`${tools_dir}/grib_get -p numberOfDataPoints $file`
   [ "$nump" = "8505906" ]
   
   count=`${tools_dir}/grib_get_data $file | wc -l`
   [ "$count" = "8505907" ]

done
