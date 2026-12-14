#!/bin/sh

# DESCRIPTION: ECC-1668: GRIB2: Modification of parameter encodings for sea ice temperature

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1668
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,units,name"
g2_wmo()
{
    ptype=$1
    paramID=$2
    expected=$3
    extra_keys=""
    if [ "$ptype" = "accum" -o "$ptype" = "avg" ]; then extra_keys="stepType=$ptype,"; fi

    $tools_dir/grib_set -s ${extra_keys}paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,${extra_keys}paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]

    result=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`
    [ "$result" = "10 2 8" ]
}

g2_wmo instant 262010 "vasit K Vertically averaged sea ice temperature"
g2_wmo avg     263010 "avg_vasit K Time-mean vertically averaged sea ice temperature"

# Cleanup
rm -f $temp
