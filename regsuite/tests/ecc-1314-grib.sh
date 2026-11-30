#!/bin/sh

# DESCRIPTION: ECC-1314: GRIB1: Memory leak if conversion to GRIB2 fails
# REQUIRES: valgrind

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1314
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
label=$my_ID

tempGrb=$TMPDIR/temp.test.$label.grib
tempLog=$TMPDIR/temp.test.$label.log
tempExe=$TMPDIR/temp.test.$label.exe

sample1=$samples_dir/gg_sfc_grib1.tmpl
${tools_dir}/grib_set -s packingType=grid_simple_matrix,localDefinitionNumber=13 $sample1 $tempGrb

# Compiler and flags for the ecCodes build tree (see include)
COMPILER=$CC
FLAGS_COMPILER=$ECCODES_CFLAGS
FLAGS_LINKER=$ECCODES_LIBS
COMPILE_AND_RUN=1

# Compile and run
if [ $COMPILE_AND_RUN -eq 1 ]; then
    SOURCE_C_FILE=$test_dir/ecc-1314.c
    
    $COMPILER -o $tempExe $SOURCE_C_FILE $FLAGS_COMPILER $FLAGS_LINKER ${ASAN_COMPILE_FLAGS:-}

    # Skip valgrind if the library is built with Thread Sanitizer (they are incompatible)
    TSAN_ENABLED=0
    if ldd $lib_dir/libeccodes.so 2>/dev/null | grep -q libtsan; then
        TSAN_ENABLED=1
        echo "Thread Sanitizer detected."
    fi

    if [ $TSAN_ENABLED -eq 0 ]; then
        valgrind --leak-check=full --log-file=$tempLog $tempExe $tempGrb >/dev/null 2>&1

        [ -f "$tempLog" ]

        grep -q "definitely lost: 0 bytes in 0 blocks" $tempLog
        grep -q "ERROR SUMMARY: 0 errors" $tempLog
    else
        echo "Running without valgrind check due to Thread Sanitizer."
        $tempExe $tempGrb >/dev/null 2>&1
        if [ $? -ne 0 ]; then
            echo "Error: Executable failed to run successfully."
            exit 1
        fi
    fi
    rm -f $tempExe
fi

# Clean up
rm -fr $tempLog $tempGrb
