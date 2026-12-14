#!/bin/sh

# DESCRIPTION: ECC-1645: Update parameter long names and move discipline 192 encoding to legacy

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1645
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

test_legacy()
{
    _pid=$1
    _old_d=$2    # legacy discipline
    _old_c=$3    # legacy category
    _old_n=$4    # legacy pnumber
    _short=$5

    ${tools_dir}/grib_set -s discipline=$_old_d,parameterCategory=$_old_c,parameterNumber=$_old_n $sample2 $temp
    grib_check_key_equals $temp paramId   "$_pid"
    grib_check_key_equals $temp shortName "$_short"
    rm -f $temp

    # GRIB1 still there
    ${tools_dir}/grib_set -s paramId=$_pid $sample1 $temp 2>/dev/null
    grib_check_key_equals $temp shortName "$_short"

    # GRIB2 encoding has been removed so setting paramId should fail
    set +e
    ${tools_dir}/grib_set -s paramId=$_pid $sample2 $temp 2>/dev/null
    status=$?
    set -e
    [ $status -ne 0 ]
}

test_legacy 210192 192 210 192 aluvdi
test_legacy 210193 192 210 193 aluvdv
test_legacy 210194 192 210 194 aluvdg
test_legacy 210195 192 210 195 alnidi
test_legacy 210196 192 210 196 alnidv
test_legacy 210197 192 210 197 alnidg

#...
#${tools_dir}/grib_compare
#${tools_dir}/grib_get
#${tools_dir}/grib_set
#grib_check_key_equals $temp k1,k2 "v1 v2"
#...

rm -f $temp
