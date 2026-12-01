#!/bin/sh

# DESCRIPTION: GRIB-733: converting packingType from grid_complex_spatial_differencing to grid_simple

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-733
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

input=$my_data/gfs.t12z.pgrb2b.0p25.f-20170102_12-021_v-725
stats=`$tools_dir/grib_get -F%.2f -p max,min $input`
[ "$stats" = "35.84 -31.79" ]
stats=`$tools_dir/grib_get -F%.4f -p avg $input`
[ "$stats" = "0.0267" ]

stats1=`$tools_dir/grib_get -F%.2f -p max,min,avg $input`

# simple matrix
${tools_dir}/grib_set -r -s dataRepresentationTemplateNumber=1 $input $temp >/dev/null 2>&1
stats2=`$tools_dir/grib_get -F%.2f -p max,min,avg $temp`
[ "$stats1" = "$stats2" ]

# Simple packing
${tools_dir}/grib_set -r -s packingType=grid_simple            $input $temp >/dev/null 2>&1
stats2=`$tools_dir/grib_get -F%.2f -p max,min,avg $temp`
[ "$stats1" = "$stats2" ]

# JPEG
${tools_dir}/grib_set -r -s packingType=grid_jpeg              $input $temp >/dev/null 2>&1
stats2=`$tools_dir/grib_get -F%.2f -p max,min,avg $temp`
[ "$stats1" = "$stats2" ]


rm -f $temp
