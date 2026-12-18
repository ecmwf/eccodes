#!/bin/sh

# DESCRIPTION: GRIB-721: Nearest functions dont work with grid_complex_spatial_differencing

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=721
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

#temp=$TMPDIR/temp.$my_ID.grib

input=${my_data}/gcsd.grib
res=`${tools_dir}/grib_get -l 44.6,1.5,1 ${input}`
[ "$res" = "12.9  " ]



#rm -f $temp
