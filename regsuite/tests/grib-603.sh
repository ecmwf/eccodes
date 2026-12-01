#!/bin/sh

# DESCRIPTION: GRIB-603 Transverse Mercator projection and negative co-ordinates

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=603
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID

${tools_dir}/grib_set \
   -s gridType=transverse_mercator,X1=-5,Y1=-10,X2=-15,Y2=-20 \
   $sample2 $temp

grib_check_key_equals $temp X1,Y1,X2,Y2 "-5 -10 -15 -20"

rm -f $temp
