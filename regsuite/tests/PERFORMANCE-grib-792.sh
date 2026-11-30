#!/bin/sh

# DESCRIPTION: GRIB-792: grib_to_netcdf takes days for grib1 file of 250,000 messages
# REQUIRES: netcdf ncdump

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=792
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.nc



check_definitions_in_install_dir $workspace

tst=$(basename $0)

input=$my_data/input.65000.grib1
num_msgs=`${tools_dir}/grib_count $input`
[ "$num_msgs" = "65000" ]

# timeout will fail if command takes longer than $duration
duration=3.5m
echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/grib_to_netcdf -o $temp $input >/dev/null
echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/grib_to_netcdf -o $temp $input >/dev/null
ncdump $temp | grep -q "time = 31287 ;"

# Clean up
rm -f $temp
