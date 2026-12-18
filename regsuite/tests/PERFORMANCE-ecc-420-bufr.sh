#!/bin/sh

# DESCRIPTION: ECC-420: bufr_dump: BUFR unpacking speed

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-420
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


tst=$(basename $0)

check_definitions_in_install_dir $workspace

tempDir=$TMPDIR/temp.test.${my_ID}.dir

# Temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

input=10000.bufr
cp $my_data/$input .
duration=13s
echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/bufr_dump -ja $input >/dev/null
echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/bufr_dump -ja $input >/dev/null


### Clean up
cd
rm -rf "$tempDir"
