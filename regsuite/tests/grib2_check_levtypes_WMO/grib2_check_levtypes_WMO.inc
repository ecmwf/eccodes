#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: Check all GRIB2 WMO parameter levypes

# Always source the include script
. ./include

set -u
this_test=check_grib2_param_levtypes_WMO

temp=$TMPDIR/temp.$this_test.grib
tempLog=$TMPDIR/temp.$this_test.log

sample2=$samples_dir/GRIB2.tmpl
latest=$($tools_dir/grib_get -p tablesVersionLatest $sample2)
tempSample=$TMPDIR/temp.sample.$this_test.tmpl
${tools_dir}/grib_set -s tablesVersion=$latest $sample2 $tempSample


rm -f $tempLog

failed=0
#echo "Using definitions dir = ${defs_dir}"

$tools_dir/codes_info -v
echo
all_params=`grep "'.*=" ${defs_dir}/grib2/paramId.def | sed -e 's/ = {//' -e "s:'::g"`
count=`echo "$all_params" | wc -l`
echo "Checking $count WMO paramIds for GRIB edition 2 ..."  | tee -a $tempLog
current=0
set +e
for pid in $(regsuite_part $all_params); do
    lt=`$tools_dir/grib_get -s paramId=$pid -plevtype $tempSample 2> /dev/null`
    if [ $? -ne 0 ]; then
        # Main reason for failure is chemical species, key=constituentType
        # This is a temporary fix
        #lt=`$tools_dir/grib_get -s productDefinitionTemplateNumber=40,paramId=$pid -plevtype $tempSample 2> /dev/null`
        echo "FATAL: could not set WMO paramId=$pid at all!"
        exit 1
    else
        current=`expr $current + 1`
        #echo "$current: $pid -> $lt"
        if [ "$lt" = "unknown" ]; then
            failed=1
            echo "ERROR: WMO paramId grib2 levtypes: Check '$pid' (levtype is unknown)" | tee -a $tempLog
        fi
    fi
done
set -e
echo
if [ "$failed" != "0" ]; then
    exit 1
fi

rm -f $temp $tempSample
rm -f $tempLog
