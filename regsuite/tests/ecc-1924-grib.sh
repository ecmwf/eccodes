#!/bin/sh

# DESCRIPTION: ECC-1924: GRIB2: Reintroduce WMO deprecated parameters to legacy for NOAA

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1924
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

test_wmo_legacy()
{
    _old_d=$1   # legacy discipline
    _old_c=$2   # legacy category
    _old_n=$3   # legacy number
    _pid=$4     # paramId
    _sname=$5   # short name

    # Create a legacy GRIB
    ${tools_dir}/grib_set -s discipline=$_old_d,parameterCategory=$_old_c,parameterNumber=$_old_n $sample2 $temp
    grib_check_key_equals $temp paramId,shortName   "$_pid $_sname"
}

test_wmo_legacy 0 0 4   3015 tmax
test_wmo_legacy 0 0 5   3016 tmin

test_wmo_legacy 0 0 14  260006 mindpd
test_wmo_legacy 0 1 27  260023 maxrh
test_wmo_legacy 0 1 28  260024 maxah
test_wmo_legacy 0 2 21  260064 maxgust
test_wmo_legacy 0 5 0   260095 nlwrs
test_wmo_legacy 0 5 1   260096 nlwrt
test_wmo_legacy 0 19 17 260161 mxsalb
test_wmo_legacy 2 0 2   228139 st
test_wmo_legacy 2 0 22  228039 sm

rm -f $temp
