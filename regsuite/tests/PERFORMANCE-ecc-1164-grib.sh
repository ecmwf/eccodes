#!/bin/sh

# DESCRIPTION: ECC-1164: grib_nearest_find performance loss software contribution patch

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1164
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempExe=$TMPDIR/temp.test.${my_ID}.exe


#check_definitions_in_install_dir $workspace

# Compiler and flags for the ecCodes build tree (see include)
COMPILER=$CC
FLAGS_COMPILER=$ECCODES_CFLAGS
FLAGS_LINKER=$ECCODES_LIBS
SOURCE_C_FILE=PERFORMANCE-ecc-1164.c

$COMPILER -o $tempExe $SOURCE_C_FILE -I${include_dir} $FLAGS_COMPILER $FLAGS_LINKER

tst=$(basename $0)

# TEST START
# ------------
duration=0.5
echo "$tst: Running command ... (expected to take $duration)"
time              $tempExe
echo "Doing timeout with $duration ..."
timeout $duration $tempExe


# Clean up
# ------------
rm -f $temp $tempExe
