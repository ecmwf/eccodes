#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: Check "typeOfLevel" key for all GRIB2 WMO parameters

# Always source the include script
. ./include

set -u
this_test=check_grib2_param_typeOfLevel_WMO
temp=$TMPDIR/temp.$this_test.grib
tempLog=$TMPDIR/temp.$this_test.log
#sample2=$samples_dir/GRIB2.tmpl

echo "Setting up the GRIB2 sample to be post-MTG2..."
sample2=$TMPDIR/temp.$this_test.tmpl
latest=$($tools_dir/grib_get -p tablesVersionLatest $samples_dir/GRIB2.tmpl)
$tools_dir/grib_set -s tablesVersion=$latest $samples_dir/GRIB2.tmpl $sample2
# Check it is post-MTG2
grib_check_key_equals $sample2 'paramIdFilename,MTG2Switch' 'paramId.def 1'


rm -f $tempLog $temp

# echo "Using definitions dir = ${defs_dir}"
paramIdFile=${defs_dir}/grib2/paramId.def
failures=0

$tools_dir/codes_info -v
echo

all_params=`grep "'.*=" ${paramIdFile} | sed -e 's/ = {//' -e "s:'::g"`
count=`echo "$all_params" | wc -l`
echo "Checking $count WMO paramIds in grib edition 2 ..."  | tee -a $tempLog
current=0

set +e
for pid in $(regsuite_part $all_params); do
    rm -f $temp
    $tools_dir/grib_set -s paramId=$pid $sample2 $temp 2>/dev/null
    if [ $? -eq 0 ]; then
        current=`expr $current + 1`
        tol=$($tools_dir/grib_get -M -p typeOfLevel $temp)
        #echo "$current: $pid -> $lt"
        if [ "$tol" = "unknown" ]; then
            echo "ERROR: WMO typeOfLevel test grib2: Check '$pid'" | tee -a $tempLog
            failures=$(( failures + 1 ))
        fi
    else
        echo "WARNING: could not set WMO paramId=$pid at all!"
    fi
done
set -e

if [ $failures -gt 0 ]; then
    echo "Failures count = $failures (total=$count)"
    exit 1
else
    echo "All OK"
    rm -f $temp $tempLog
    exit 0
fi
exit 0
