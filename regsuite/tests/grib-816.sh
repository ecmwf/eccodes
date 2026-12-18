#!/bin/sh

# DESCRIPTION: GRIB-816: grib_get: nearest function with multiple files gives incorrect results

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=816
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

#temp=$TMPDIR/temp.$this_test.grib

inputA=${my_data}/reduced_latlon_surface.grib1
inputB=${my_data}/reduced_gaussian_surface.grib1

res=`${tools_dir}/grib_get -l 0,0 $inputB`
[ "$res" = "300.502 300.83 301.112 300.401 " ]

res=`${tools_dir}/grib_get -l 0,0 $inputA $inputB`
[ "$res" = "1.12087 1.12869 1.11306 1.12087 
300.502 300.83 301.112 300.401 " ]

#rm -f $temp
