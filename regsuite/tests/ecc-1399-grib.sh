#!/bin/sh

# DESCRIPTION: ECC-1399: Add parameters for additional precipitation type severity and frequency

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1399
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,units,name"

g2_wmo()
{
    paramID=$1
    expected=$2

    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    
    result=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
    [ "$result" = "0 1" ]
}

#########################
# GRIB2 representation
#########################
#      paramId "shortName units name"
g2_wmo 260338  "ptype_sev6h (Code table 4.201) Precipitation type (most severe) in the last 6 hours"
g2_wmo 260339  "ptype_freq6h (Code table 4.201) Precipitation type (most frequent) in the last 6 hours"

rm -f $temp
