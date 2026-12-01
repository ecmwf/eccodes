#!/bin/sh

# DESCRIPTION: Check "typeOfLevel" key for all GRIB2 ERA6 parameters

# Always source the include script
. ./include

set -u
this_test=check_grib2_param_typeOfLevel_ERA6
temp=$TMPDIR/temp.$this_test.grib
tempLog=$TMPDIR/temp.$this_test.log
# Use a sample which has a MARS local section (Section 2)
sample2=$samples_dir/reduced_gg_pl_32_grib2.tmpl

rm -f $tempLog $temp

paramIdFile=${defs_dir}/grib2/localConcepts/era6/paramId.def
failures=0

#$tools_dir/codes_info -v
#echo

all_params=`grep "'.*=" ${paramIdFile} | sed -e 's/ = {//' -e "s:'::g"`
count=`echo "$all_params" | wc -l`
echo "Checking $count ERA6 paramIds for grib edition 2 ..."  | tee -a $tempLog
current=0
set +e
for pid in $all_params; do
    rm -f $temp
    run_test=1
    # Exclude Experimental products
    #case "$pid" in
    #    212*) run_test=0;;
    #    216*) run_test=0;;
    #esac
    if [ $run_test -eq 0 ]; then
        continue
    fi

    set_ok=1
    $tools_dir/grib_set -s marsClass=e6,paramId=$pid $sample2 $temp 2>/dev/null
    if [ $? -ne 0 ]; then
        $tools_dir/grib_set -s marsClass=e6,is_chemical=1,paramId=$pid $sample2 $temp 2>/dev/null
        if [ $? -ne 0 ]; then
            set_ok=0
        fi
    fi

    if [ $set_ok -eq 1 ]; then
        current=`expr $current + 1`
        tol=$($tools_dir/grib_get -M -p typeOfLevel $temp)
        #echo "$current: $pid -> $lt"
        if [ "$tol" = "unknown" ]; then
            echo "ERROR: ERA6 typeOfLevel test grib2: Check '$pid'" | tee -a $tempLog
            failures=$(( failures + 1 ))
        fi
    else
        echo "WARNING: could not set ERA6 paramId=$pid at all!"
    fi
done
set -e

rm -f $temp $tempLog
if [ $failures -gt 0 ]; then
    echo "Failures count = $failures (total=$count)"
    exit 1
else
    echo "All OK"
fi
