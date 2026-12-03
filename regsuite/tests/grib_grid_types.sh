#!/bin/sh

# DESCRIPTION: GribGridTypes: Test various keys in grids

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=GribGridTypes
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# Grids for edition 1 (subset we support)
grids1="
 regular_ll
 mercator
 polar_stereographic
 lambert
 space_view"

# Grids for edition 2 (subset we support)
grids2="
 regular_ll
 regular_gg
 mercator
 polar_stereographic
 lambert
 lambert_azimuthal_equal_area
 space_view"

KEYS="Ni,Nx,Nj,Ny,numberOfPointsAlongXAxis,numberOfPointsAlongYAxis"
for g in $grids1; do
  $tools_dir/grib_set -s gridType=$g $sample1 $temp
  $tools_dir/grib_get -p $KEYS $temp > /dev/null
done
for g in $grids2; do
  $tools_dir/grib_set -s gridType=$g $sample2 $temp
  $tools_dir/grib_get -p $KEYS $temp > /dev/null
done

#grib_check_key_equals $temp k1,k2 "v1 v2"
#...

rm -f $temp
