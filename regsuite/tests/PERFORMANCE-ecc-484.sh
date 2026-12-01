#!/bin/sh

# DESCRIPTION: ECC-484: Performance of logical AND/OR in bufr_filter

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-484
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


check_definitions_in_install_dir $workspace

tempDir=$TMPDIR/temp.test.${my_ID}.dir
tst=$(basename $0)

# Temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

# Copy files for fast access
cp $my_data/* .

input=ecmf.sat.bufr
rules=request.filter
duration=53
echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/bufr_filter $rules $input 2>/dev/null
echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/bufr_filter $rules $input 2>tempErrs

# There should have been no errors printed
[ ! -s tempErrs ]

# 4 new files are created
cmp grad.dont_use not_grad.rest
cmp grad.rest     not_grad.dont_use

### Clean up
cd
rm -rf "$tempDir"
