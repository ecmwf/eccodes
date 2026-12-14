#!/bin/sh

# DESCRIPTION: GRIB-747: performance improvement on grib_get_double_array

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=747
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID


check_definitions_in_install_dir $workspace


input=$my_data/nonMod8.grb
num_msgs=`${tools_dir}/grib_count $input`
[ "$num_msgs" = "326" ]

tst=$(basename $0)

# timeout will fail if command takes longer than X seconds
duration=2.6
echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/grib_ls -n statistics $input >/dev/null
echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/grib_ls -n statistics $input >/dev/null

# Clean up
rm -f $temp
