#!/bin/sh

# DESCRIPTION: GRIB-744 Create computed key to indicate if gaussian grid is octahedral

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=744
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib

# Sample files: plain REGULAR gaussian
for s in $samples_dir/regular_gg_*tmpl; do
    grib_check_key_equals $s isOctahedral 0
done
# Sample files: plain reduced gaussian
for s in $samples_dir/reduced_gg_*tmpl; do
    grib_check_key_equals $s isOctahedral 0
done

# Check actual N=640 octahedral grib2 file
input=$my_data/oct_mesh_data.grib2
grib_check_key_equals $input isOctahedral 1

rm -f $temp

