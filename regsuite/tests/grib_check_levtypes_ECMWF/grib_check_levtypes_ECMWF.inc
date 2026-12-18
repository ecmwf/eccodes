#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: Check key "levtype" for all ECMWF GRIB2 parameters

# Always source the include script
. ./include

set -u
this_test=check_grib2_param_levtypes_ECMWF
temp=$TMPDIR/temp.$this_test.grib
tempLog=$TMPDIR/temp.$this_test.log
sample2=$samples_dir/GRIB2.tmpl

sample_latest=$TMPDIR/temp.$this_test.tmpl

# Use latest GRIB2 tables version
latest_wmo_version=`${tools_dir}/grib_get -p tablesVersionLatest $sample2`
${tools_dir}/grib_set -s tablesVersion=$latest_wmo_version $sample2 $sample_latest


rm -f $tempLog

failed=0

pfile="${defs_dir}/grib2/localConcepts/ecmf/paramId.def"
#echo "Using $pfile"

all_params=`grep "'.*=" ${pfile} | sed -e 's/ = {//' -e "s:'::g"`
count=`echo "$all_params" | wc -l`
echo "Checking $count ECMWF paramIds in grib edition 2 ..."  | tee -a $tempLog
current=0
set +e
for pid in $(regsuite_part $all_params); do
    run_test=1
    # Exclude Experimental products
    case "$pid" in
        212*) run_test=0;;
        216*) run_test=0;;
    esac
    if [ $run_test -eq 0 ]; then
        continue
    fi
    lt=`$tools_dir/grib_get -s paramId=$pid -plevtype $sample_latest  2> /dev/null`
    if [ $? -ne 0 ]; then
        lt=`$tools_dir/grib_get -s stepType=accum,paramId=$pid -plevtype $sample_latest 2> /dev/null`
    fi
    if [ $? -eq 0 ]; then
        current=`expr $current + 1`
        #echo "$current: $pid -> $lt"
        if [ "$lt" = "unknown" ]; then
            failed=1
            echo "ERROR: ECMWF paramId test grib2: Check '$pid'" | tee -a $tempLog
        fi
    else
        echo "WARNING: could not set ECMWF paramId=$pid at all!"
    fi
done
set -e
echo
echo "Tested $current parameters"

if [ "$failed" != "0" ]; then
    exit 1
fi

rm -f $temp
rm -f $tempLog $sample_latest
