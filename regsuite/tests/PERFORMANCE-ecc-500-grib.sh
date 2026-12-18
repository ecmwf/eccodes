#!/bin/sh

# DESCRIPTION: ECC-500: grib2: grib_ls using local parameter takes longer than WMO parameter

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-500
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=temp.$this_test
tempDir=$TMPDIR/temp.test.${this_test}.dir


check_definitions_in_install_dir $workspace

# Temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir
cp $my_data/small.4x.ret128 .
cp $my_data/small.4x.ret162 .

# MARS retrieval req162 used and result duplicated 4 times and data payload removed
# We are only interested in the meta-data for this test

tst=$(basename $0)

# --------------------------------------------
# First try a grib2 file with WMO codes.
# Code table is present: tables/5/4.2.0.1.table
# ----------------------------------------------
input=small.4x.ret128
duration=3.4s
echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/grib_ls $input >/dev/null
echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/grib_ls $input >/dev/null

# -------------------------------------------
# Now grib2 file with ECMWF local codes.
# Code table is assumed not to be there:
#  tables/5/4.2.192.162.table
# -------------------------------------------
input=small.4x.ret162
duration=5.3s
echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/grib_ls $input >/dev/null
echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/grib_ls $input >/dev/null

# Clean up
cd
rm -rf "$tempDir"
