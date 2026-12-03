#!/bin/sh

# DESCRIPTION: GRIB-759: Add extra gridTypes for other reduced gaussian grids: rotated, stretched etc

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=759
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB2.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$this_test.grib

# Decoding
###########
# Decoding existing types
grib_check_key_equals $my_data/x.rotated_gg.grib1           gridType rotated_gg
grib_check_key_equals $my_data/x.rotated_gg.grib2           gridType rotated_gg

grib_check_key_equals $my_data/x.stretched_gg.grib1         gridType stretched_gg
grib_check_key_equals $my_data/x.stretched_gg.grib2         gridType stretched_gg

grib_check_key_equals $my_data/x.stretched_rotated_gg.grib1 gridType stretched_rotated_gg
grib_check_key_equals $my_data/x.stretched_rotated_gg.grib2 gridType stretched_rotated_gg

# Decoding new types: reduced gaussian grids
grib_check_key_equals $my_data/x.reduced_rotated_gg.grib1           gridType reduced_rotated_gg
grib_check_key_equals $my_data/x.reduced_rotated_gg.grib2           gridType reduced_rotated_gg

grib_check_key_equals $my_data/x.reduced_stretched_gg.grib1         gridType reduced_stretched_gg
grib_check_key_equals $my_data/x.reduced_stretched_gg.grib2         gridType reduced_stretched_gg

grib_check_key_equals $my_data/x.reduced_stretched_rotated_gg.grib1 gridType reduced_stretched_rotated_gg
grib_check_key_equals $my_data/x.reduced_stretched_rotated_gg.grib2 gridType reduced_stretched_rotated_gg

# Encoding
#############
for edition in 1 2; do
   sample=$samples_dir/GRIB$edition.tmpl
   for type in rotated_gg stretched_gg stretched_rotated_gg; do
      grid_in=regular_$type
      grid_out=$type
      ${tools_dir}/grib_set -s gridType=$grid_in $sample $temp
      grib_check_key_equals $temp gridType $grid_out
      rm $temp
   done
done

# Clean up
rm -f $temp
