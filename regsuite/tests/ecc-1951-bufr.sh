#!/bin/sh

# DESCRIPTION: ECC-1951: BUFR: A memory leak occurs when pack=1 fails
# REQUIRES: valgrind

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1951
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempBufr=$TMPDIR/temp.test.${my_ID}.bufr
tempLog=$TMPDIR/temp.test.${my_ID}.log
sample=$samples_dir/BUFR4.tmpl

# Skip valgrind if the library is built with Thread Sanitizer (they are incompatible)
TSAN_ENABLED=0
if ldd $lib_dir/libeccodes.so 2>/dev/null | grep -q libtsan; then
    TSAN_ENABLED=1
    echo "Thread Sanitizer detected."
fi

if [ $TSAN_ENABLED -eq 0 ]; then
    set +e
    valgrind --leak-check=full --log-file=$tempLog ${tools_dir}/bufr_set -s pack=1 $sample $tempBufr 2>/dev/null
    status=$?
    set -e
    [ $status -ne 0 ]
    # cat $tempLog
    grep -q "definitely lost: 0 bytes in 0 blocks" $tempLog
    grep -q "ERROR SUMMARY: 0 errors from 0 contexts" $tempLog
else
    echo "Running without valgrind check due to Thread Sanitizer."
    set +e
    ${tools_dir}/bufr_set -s pack=1 $sample $tempBufr 2>/dev/null
    status=$?
    set -e
    if [ $status -ne 242 ]; then
        echo "Error: Executable failed to run successfully."
        exit 1
    fi
fi

# Clean up
rm -f $tempBufr $tempLog
