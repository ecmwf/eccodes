#!/bin/sh

# DESCRIPTION: ECC-206: Support the GRIB-API environment variable names
# Uses the data from definition_path test

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-206
this_test=$my_ID
my_data=${data_dir}/DefPath   # Using another test's data

sample2=$samples_dir/GRIB2.tmpl


temp=$TMPDIR/temp.$my_ID.grib
tempSample=$TMPDIR/temp.$my_ID.tmpl
rm -f $temp $tempSample

# Migration to GRIB2
tvSwitch=`${tools_dir}/grib_get -p tablesVersionMTG2Switch $sample2`
tvSwitch=$((tvSwitch+1))


do_test()
{
    testname=$1
    #echo "Doing $testname ..."
    # ${tools_dir}/codes_info
    ${tools_dir}/grib_set -s tablesVersion=$tvSwitch $sample2 $tempSample
    ${tools_dir}/grib_set -s shortName=satan  $tempSample $temp 2>/dev/null
    set `$tools_dir/grib_get -p paramId $temp`
    [ "$1" = "666666" ]

    set `$tools_dir/grib_get -p name $temp`
    [ "$1" = "Satan" ]
}

curr_defs=`${INFO_TOOL} -d`

# Test 1: use env var from grib_api and not ecCodes
# ---------------------------------------------------
export GRIB_DEFINITION_PATH=${my_data}:${curr_defs}
unset ECCODES_DEFINITION_PATH
do_test Test1


# Test 2: use env var from both grib_api and ecCodes
# ---------------------------------------------------
export GRIB_DEFINITION_PATH=${my_data}:${curr_defs}
export ECCODES_DEFINITION_PATH=${my_data}:${curr_defs}
do_test Test2


# Test 3: use env var from ecCodes and not grib_api
# ---------------------------------------------------
unset GRIB_DEFINITION_PATH
export ECCODES_DEFINITION_PATH=${my_data}:${curr_defs}
do_test Test3
   

# Test 4: unset both env vars. Expecting failure
# ---------------------------------------------------
unset GRIB_DEFINITION_PATH
unset ECCODES_DEFINITION_PATH
set +e
do_test Test4
status=$?
set -e
[ $status -ne 0 ]

rm -f $temp
rm -f $tempSample
