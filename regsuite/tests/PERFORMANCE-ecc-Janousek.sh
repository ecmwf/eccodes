#!/bin/sh

# DESCRIPTION: ECC-???: Performance deterioration (Janousek issue)
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-Janousek
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK
print_python3_info

check_definitions_in_install_dir $workspace

tempDir=$TMPDIR/temp.test.${my_ID}.dir
pythonScript=$test_dir/bufr_janousek_unpack.py

# Temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

# Copy input BUFR file for fast access
cp $my_data/temp.bufr .

tst=$(basename $0)

duration=21s
echo "$tst: Running command ... (expected to take $duration)"
time        $PYTHON_EXEC $pythonScript
echo "Doing timeout with $duration ..."
timeout $duration $PYTHON_EXEC $pythonScript


### Clean up
cd
rm -rf "$tempDir"
