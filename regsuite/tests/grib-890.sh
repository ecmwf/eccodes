#!/bin/sh

# DESCRIPTION: GRIB-890 key gridName

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=890
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.grib

# Sample files: plain REGULAR gaussian (N=32)
for s in $samples_dir/regular_gg_*tmpl; do
    grib_check_key_equals $s N,gridName "32 F32"
done

# Sample files: plain reduced gaussian (non-octahedral)
for s in $samples_dir/reduced_gg_pl_512_grib*.tmpl; do
    grib_check_key_equals $s N,gridName "512 N512"
done

# Check actual octahedral grib2 file
input=${data_dir}/GRIB-854/octah01.grib2
grib_check_key_equals $input isOctahedral,N,gridName "1 1280 O1280"

input=${data_dir}/GRIB-744/oct_mesh_data.grib2
grib_check_key_equals $input isOctahedral,N,gridName "1 640 O640"

rm -f $temp

