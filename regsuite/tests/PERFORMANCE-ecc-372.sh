#!/bin/sh

# DESCRIPTION: ECC-372: Performance improvement of search by rank
# REQUIRES: python network

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-372
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


#export PYTHONPATH=$python_dir
#export ECCODES_DIR=$WORK
#if [ "$python_dir" = "NOT FOUND" ]; then
#    echo "THIS TEST HAS BEEN DISABLED! No python bindings installed"
#    exit 0
#fi

export ECCODES_DIR=$WORK
print_python3_info

check_definitions_in_install_dir $workspace

tempDir=$TMPDIR/temp.test.${my_ID}.dir
tempPy=temp.test.${my_ID}.py

# Temporary directory
rm -rf $tempDir
mkdir $tempDir
cd $tempDir

# Download input BUFR file
FILE=ias1_240.bufr
bufr_download $FILE

${tools_dir}/bufr_dump -Epython $FILE > $tempPy

tst=$(basename $0)

duration=1.1s
echo "$tst: Running command ... (expected to take $duration)"
time              $PYTHON_EXEC $tempPy >/dev/null
echo "Doing timeout with $duration ..."
timeout $duration $PYTHON_EXEC $tempPy >/dev/null

# Output from bufr_dump is always called outfile.bufr
duration=0.3s
echo "$tst: Running command ... (expected to take $duration)"
time              ${tools_dir}/bufr_compare $FILE outfile.bufr
echo "Doing timeout with $duration ..."
timeout $duration ${tools_dir}/bufr_compare $FILE outfile.bufr

### Clean up
cd
rm -rf "$tempDir"
