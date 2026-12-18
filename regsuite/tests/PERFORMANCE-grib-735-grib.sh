#!/bin/sh

# DESCRIPTION: GRIB-735: Performance: decoding large grib1 files from some centres

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=735
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


check_definitions_in_install_dir $workspace


# Die if listing takes too long
input=${my_data}/lfpw.10000msgs.grib1

tst=$(basename $0)

duration=5.0s
echo "$tst: Running command ... (expected to take $duration)"
time      $tools_dir/grib_ls ${input} >/dev/null
echo "Doing timeout with $duration ..."
timeout $duration $tools_dir/grib_ls ${input} >/dev/null
