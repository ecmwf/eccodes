#!/bin/sh

# DESCRIPTION: ECC-386: Slow-down of read routine
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-386
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempExe=$TMPDIR/temp.test.${my_ID}.exe


export ECCODES_DIR=$WORK
print_python3_info

check_definitions_in_install_dir $workspace

# Compiler and flags for the ecCodes build tree (see include)
COMPILER=$CC
FLAGS_COMPILER=$ECCODES_CFLAGS
FLAGS_LINKER=$ECCODES_LIBS
SOURCE_C_FILE=PERFORMANCE-ecc-386.c

$COMPILER -o $tempExe $SOURCE_C_FILE -I${include_dir} $FLAGS_COMPILER $FLAGS_LINKER

# Debugging
# ------------
#time $tempExe $my_data/test_file.grb
#time $tempExe $my_data/tt12.grb2

tst=$(basename $0)

# TEST START
# ------------
# Test 1: edition=2 bitsPerValue=16 numberOfValues=1280000
duration=2.6
echo "$tst: Running command ... (expected to take $duration)"
time              $tempExe $my_data/test_file.grb
echo "Doing timeout with $duration ..."
timeout $duration $tempExe $my_data/test_file.grb

# Test 2: edition=2 bitsPerValue=16 numberOfValues=6599680
duration=11.3
echo "$tst: Running command ... (expected to take $duration)"
time              $tempExe $my_data/tt12.grb2
echo "Doing timeout with $duration ..."
timeout $duration $tempExe $my_data/tt12.grb2


# Clean up
# ------------
rm -f $temp $tempExe
