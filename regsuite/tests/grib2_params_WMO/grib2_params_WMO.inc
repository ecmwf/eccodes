#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: Test WMO grib2 parameters (check input pid == output pid)

# Always source the include script
. ./include

set +e
this_test=grib_params_WMO
temp=$TMPDIR/temp.$this_test.grib
tempLog=$TMPDIR/temp.$this_test.log
sample2=$TMPDIR/temp.$this_test.tmpl

latest=$($tools_dir/grib_get -p tablesVersionLatest $samples_dir/GRIB2.tmpl)
# Unset the typeOfFirstFixedSurface to cater for parameters which differ in only this key
# e.g., tp and tpfa
$tools_dir/grib_set -s typeOfFirstFixedSurface=255,tablesVersion=$latest $samples_dir/GRIB2.tmpl $sample2
# Check it is post-MTG2
grib_check_key_equals $sample2 'paramIdFilename,MTG2Switch' 'paramId.def 1'


rm -f $tempLog

failed=0
tests_running_sequentially=0
if ( set -u; echo "$TESTS_RUNNING_IN_PARALLEL" ) &> /dev/null; then
   echo "Tests are running in parallel"
else
   tests_running_sequentially=1
fi

echo "Using definitions dir = ${defs_dir}"

# Global
is_known=0
#-----------------
# If the input -> output clash is a known case, set is_known to 1. Otherwise 0
is_known_paramId_failure()
{
    # Argument is of the form "input:output"
    _arg=$1
    #_input_pid=$(echo $_arg | awk -F: '{print $1}')
    #_output_pid=$(echo $_arg | awk -F: '{print $2}')

    # List of mappings (in -> out) which are known
    #known_list="235013:260048
#                162108:228228
#                54:134  235098:235134
#                156:228002
#                235013:235055
#                162158:260048"
    known_list=""
    is_known=0
    for _p in $known_list; do
        if [ "$_arg" = "$_p" ]; then is_known=1; break; fi
    done
}

# Turn off verbose
set +x

# Check all WMO paramIds in GRIB2
#######################################
all_params=$(grep "'.*=" ${defs_dir}/grib2/paramId.def | sed -e 's/ = {//' -e "s:'::g")
count=`echo "$all_params" | wc -l`
echo "Checking $count WMO paramIds for grib edition 2 ..."  | tee -a $tempLog
current=0
err_count=0
mismatch_count=0
for pid in $(regsuite_part $all_params); do
    current=`expr $current + 1`
    percent=`expr $current \* 100 / $count`
    if [ $tests_running_sequentially -eq 1 ]; then
        echo -ne "##### paramIds (${percent}%)\r"
    fi
    $tools_dir/grib_set -s paramId=$pid $sample2 $temp 2> /dev/null
    if [ $? -eq 0 ]; then
        set `$tools_dir/grib_get -M -p paramId $temp`
        if [ "$1" != "$pid" ]; then
            if [ "$1" = "0" ]; then
                echo "ERROR: WMO paramId test grib2: Check '$pid'" | tee -a $tempLog
                err_count=$((err_count + 1))
                failed=1
            fi
            pid_in=$pid
            pid_out=$1
            echo "WARNING: WMO paramId test grib2: Input=$pid_in but output=$pid_out" | tee -a $tempLog
            is_known_paramId_failure "$pid_in:$pid_out"
            if [ $is_known -eq 1 ]; then
                echo "         NOTE:  $pid_in -> $pid_out is a known case!"
            else
                echo "         ERROR: Check the encodings of '$pid_in' and '$pid_out'"
                echo
                mismatch_count=$((mismatch_count + 1))
                failed=1
            fi
            #echo "         Known cases: 54, 156 " | tee -a $tempLog
        fi
    else
        echo
        echo "ERROR: Could not set paramId to $pid at all" | tee -a $tempLog
        err_count=$((err_count + 1))
        failed=1
    fi
done
rm -f $temp $sample2

echo
if [ $err_count -gt 0 ]; then
    echo "Num errors: $err_count" | tee -a $tempLog
    exit 1
fi
if [ $mismatch_count -gt 0 ]; then
    echo "Num mismatches: $mismatch_count" | tee -a $tempLog
    exit 1
fi
