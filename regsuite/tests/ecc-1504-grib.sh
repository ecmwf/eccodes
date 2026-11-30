#!/bin/sh

# DESCRIPTION: ECC-1504: Make deprecated WMO parameters legacy

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1504
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}.grib
sample2=$samples_dir/GRIB2.tmpl

test_legacy()
{
    _pid=$1
    _disc=$2    # legacy discipline
    _cat=$3     # legacy category
    _num=$4     # legacy pnumber
    _name=$5    # shortName

    ${tools_dir}/grib_set -s discipline=$_disc,parameterCategory=$_cat,parameterNumber=$_num $sample2 $temp
    grib_check_key_equals $temp paramId $_pid
    grib_check_key_equals $temp shortName "$_name"

    # This should fail
    set +e
    ${tools_dir}/grib_set -s paramId=$_pid $sample2 $temp 2>/dev/null
    status=$?
    set -e
    [ $status -ne 0 ]
}

test_legacy 260185 2 0 9   soilw
test_legacy 260201 2 3 1   uplst
test_legacy 260202 2 3 2   uplsm
test_legacy 260203 2 3 3   lowlsm
test_legacy 260204 2 3 4   botlst
test_legacy 260205 2 3 5   soill
test_legacy 260207 2 3 7   smref
test_legacy 260208 2 3 8   smdry
test_legacy 260209 2 3 9   poros


rm -f $temp

