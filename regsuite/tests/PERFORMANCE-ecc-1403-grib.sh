#!/bin/sh

# DESCRIPTION: ECC-1403: codes_grib_nearest_find too slow

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1403
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$this_test
tempDir=$TMPDIR/temp.test.${this_test}.dir



# ----------------
# Test with 50msgs
# ----------------
input=$my_data/50msgs.grib
lsm=$my_data/lsm.grib
duration=3.6s
tst=$(basename $0)
echo "$tst: Running command ... (expected to take $duration)"
time               ${tools_dir}/grib_ls -l 63.27,29.61,1,$lsm  $input > $temp
echo "Doing timeout with $duration ..."
timeout $duration  ${tools_dir}/grib_ls -l 63.27,29.61,1,$lsm  $input > /dev/null
rm -f $temp

# ----------------
# Test with JPEG
# ----------------
input=$my_data/AROMEHR_2022-05-13T00_first_message.grib2
lat=50
lon=10
grib_check_key_equals $input packingType,gridType 'grid_jpeg regular_ll'
duration=2s
echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/grib_ls -l $lat,$lon,1 $input > $temp
echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/grib_ls -l $lat,$lon,1 $input >/dev/null

grep -q "Grid Point chosen #4 index=1514740" $temp
grep -q "4.80042      $" $temp


# Clean up
rm -f $temp
