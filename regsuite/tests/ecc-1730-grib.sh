#!/bin/sh

# DESCRIPTION: ECC-1730: GRIB2: replace encodings of instantaneous turbulent surface stress component parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1730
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

    ${tools_dir}/grib_set -s \
       discipline=$_disc,parameterCategory=$_cat,parameterNumber=$_num,typeOfFirstFixedSurface=1 \
       $sample2 $temp
    grib_check_key_equals $temp paramId $_pid
    grib_check_key_equals $temp shortName "$_name"
    rm -f $temp

    ${tools_dir}/grib_set -s paramId=$_pid $sample2 $temp
    grib_check_key_equals $temp discipline,parameterCategory "0 2"
    pn=$(${tools_dir}/grib_get -p parameterNumber $temp)
    [ $pn -eq 62 -o $pn -eq 63 ]
}

test_legacy 229 0 2 38 iews
test_legacy 230 0 2 37 inss

rm -f $temp
