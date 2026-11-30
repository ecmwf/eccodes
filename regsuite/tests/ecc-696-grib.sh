#!/bin/sh

# DESCRIPTION: ECC-696: Valgrind error: grib_get_data on reduced gaussian sub-area
# REQUIRES: valgrind

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-696
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempLog=$TMPDIR/temp.test.${my_ID}.log

input=$my_data/G2.grib2
set +e
valgrind --error-exitcode=1 --log-file=$tempLog ${tools_dir}/grib_get_data $input >/dev/null 2>&1 
status=$?
set -e
#echo "status = $status"
#[ $status -eq 240 ]

if grep -q Invalid $tempLog; then
    echo "Valgrind log had the word 'Invalid'! See $tempLog"
    exit 1
fi

rm -f $tempLog
