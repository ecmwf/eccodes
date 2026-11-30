#!/bin/sh

# DESCRIPTION: GRIB-574 Polar Stereographic iterator

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=574
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID
rm -f $temp

###############################################
# Iterator
###############################################
grib=CMC_hrdps_east_TMP_TGL_2_ps2.5km_2014081512_P000-00.grib2
input=${my_data}/$grib
ref=${my_ref}/${grib}.ggdata
${tools_dir}/grib_get_data -F%g $input > $temp
diff $ref $temp > /dev/null

# Test the sample files. Check we do not get NaN!
grib=polar_stereographic_pl_grib1.tmpl
input=${samples_dir}/$grib
ref=${my_ref}/${grib}.ggdata
${tools_dir}/grib_get_data $input > $temp
diff $ref $temp > /dev/null

###############################################
# New keys for grib1 and grib2
###############################################
grib=polar_stereographic_pl_grib1.tmpl
input=${samples_dir}/$grib
grib_check_key_equals $input southPoleOnProjectionPlane 0

grib=CMC_hrdps_east_TMP_TGL_2_ps2.5km_2014081512_P000-00.grib2
input=${my_data}/$grib
grib_check_key_equals $input southPoleOnProjectionPlane 0

rm -f $temp
