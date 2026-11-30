#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: Check "typeOfLevel" key for all GRIB2 ECMWF parameters

# Always source the include script
. ./include

set -u
this_test=check_grib2_param_typeOfLevel_ECMWF
temp=$TMPDIR/temp.$this_test.grib
tempLog=$TMPDIR/temp.$this_test.log
sample2=$samples_dir/GRIB2.tmpl

sample_latest=$TMPDIR/temp.$this_test.tmpl

# Use latest GRIB2 tables version
latest_wmo_version=`${tools_dir}/grib_get -p tablesVersionLatest $sample2`
${tools_dir}/grib_set -s tablesVersion=$latest_wmo_version $sample2 $sample_latest

rm -f $tempLog $temp

paramIdFile=${defs_dir}/grib2/localConcepts/ecmf/paramId.def
failures=0

#$tools_dir/codes_info -v
#echo

all_params=`grep "'.*=" ${paramIdFile} | sed -e 's/ = {//' -e "s:'::g"`
count=`echo "$all_params" | wc -l`
echo "Checking $count ECMWF paramIds for grib edition 2 ..."  | tee -a $tempLog
current=0
set +e
for pid in $(regsuite_part $all_params); do
    rm -f $temp
    run_test=1
    # Exclude Experimental products
    case "$pid" in
        212*) run_test=0;;
        216*) run_test=0;;
    esac
    if [ $run_test -eq 0 ]; then
        continue
    fi

    set_ok=1
    $tools_dir/grib_set -s paramId=$pid $sample_latest $temp 2>/dev/null
    if [ $? -ne 0 ]; then
        $tools_dir/grib_set -s stepType=accum,paramId=$pid $sample_latest $temp 2>/dev/null
        if [ $? -ne 0 ]; then
            set_ok=0
        fi
    fi
    
    if [ $set_ok -eq 1 ]; then
        current=`expr $current + 1`
        tol=$($tools_dir/grib_get -M -p typeOfLevel $temp)
        #echo "$current: $pid -> $lt"
        if [ "$tol" = "unknown" ]; then
            echo "ERROR: ECMWF typeOfLevel test grib2: Check '$pid'" | tee -a $tempLog
            failures=$(( failures + 1 ))
        fi
    else
        echo "WARNING: could not set ECMWF paramId=$pid at all!"
    fi
done
set -e

rm -f $temp $tempLog $sample_latest

if [ $failures -gt 0 ]; then
    echo "Failures count = $failures (total=$count)"
    exit 1
else
    echo "All OK"
fi
