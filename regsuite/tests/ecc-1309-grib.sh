#!/bin/sh

# DESCRIPTION: ECC-1309: GRIB2: new precipitation type diagnostics 'most severe' and 'most frequent'

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1309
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

    result=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`
    [ "$result" = "0 1 19" ]
}

# ---------------------------
#      paramId 'shortName units name'
g2_wmo 260318  'ptype_sev1h (Code table 4.201) Precipitation type (most severe) in the last 1 hour'
g2_wmo 260319  'ptype_sev3h (Code table 4.201) Precipitation type (most severe) in the last 3 hours'
g2_wmo 260320  'ptype_freq1h (Code table 4.201) Precipitation type (most frequent) in the last 1 hour'
g2_wmo 260321  'ptype_freq3h (Code table 4.201) Precipitation type (most frequent) in the last 3 hours'

rm -f $temp
