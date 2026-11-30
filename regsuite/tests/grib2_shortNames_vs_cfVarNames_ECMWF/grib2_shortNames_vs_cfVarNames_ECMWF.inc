#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: Check cfVarNames vs shortNames (grib2 ECMWF)

# Always source the include script
. ./include

set +e
this_test=grib2_shortNames_vs_cfVarNames_ECMWF
temp=$TMPDIR/temp.$this_test.grib
tempLog=$TMPDIR/temp.$this_test.log
sample2=$samples_dir/GRIB2.tmpl

rm -f $tempLog

failed=0
tests_running_sequentially=0
if ( set -u; echo "$TESTS_RUNNING_IN_PARALLEL" ) &> /dev/null; then
   echo "Tests are running in parallel"
else
   tests_running_sequentially=1
fi

echo "Using definitions dir = ${defs_dir}"

is_known=0
# If the pair are a known case, set is_known to 1. Otherwise 0
is_known_failure()
{
    # Argument is of the form "cfVarName:shortName"
    _arg=$1
    # See https://jira.ecmwf.int/browse/ECC-712
    # re intentionally keeping cf different from shortName
    known_list="siconc:ci"
    is_known=0
    for _p in $known_list; do
        if [ "$_arg" = "$_p" ]; then is_known=1; break; fi
    done
}

verbose=0

# Check all ECMWF paramIds in GRIB2
###################################
all_params=`grep "'.*=" ${defs_dir}/grib2/localConcepts/ecmf/paramId.def | sed -e 's/ = {//' -e "s:'::g"`
count=`echo "$all_params" | wc -l`
echo "Checking $count ECMWF parameters for GRIB edition 2 ..."  | tee -a $tempLog
current=0
err_count=0
for pid in $(regsuite_part $all_params); do
    current=`expr $current + 1`
    percent=`expr $current \* 100 / $count`
    if [ $tests_running_sequentially -eq 1 ]; then
        echo -ne "##### parameters (${percent}%)\r"
    fi
    set_ok=1
    $tools_dir/grib_set -s paramId=$pid $sample2 $temp 2> /dev/null
    if [ $? -ne 0 ]; then
        # Failed. So try accum
        $tools_dir/grib_set -s stepType=accum,paramId=$pid $sample2 $temp 2> /dev/null
        if [ $? -ne 0 ]; then
            set_ok=0
        fi
    fi
    if [ $set_ok -eq 1 ]; then
        cfv=`$tools_dir/grib_get -M -p cfVarName $temp`
        snm=`$tools_dir/grib_get -M -p shortName $temp`
        if [ "$cfv" = "unknown" ]; then
            echo "ERROR: Check cfVarName of paramId=$pid (unknown)"| tee -a $tempLog
            err_count=$((err_count + 1))
            failed=1
        fi
        if [ "$cfv" != "$snm" ]; then
            # Does shortName begin with a digit?
            isdigit=0
            first=$(echo $snm | cut -c1)
            if [[ $first =~ ^[0-9]+$ ]]; then
                isdigit=1
            fi
            if [[ "$snm" != "~" && $isdigit = 0 ]]; then
                is_known_failure "$cfv:$snm"
                if [ $is_known -eq 1 ]; then
                    echo "NOTE:  cfVarName=$cfv shortName=$snm is a known case"| tee -a $tempLog
                else
                    echo
                    echo "ERROR: Check cfVarName of paramId=$pid (cfVarName=$cfv shortName=$snm)"| tee -a $tempLog
                    err_count=$((err_count + 1))
                    failed=1
                fi
            fi
        else
            if [ $verbose -eq 1 ]; then
                echo "Count $current: cfv=$cfv snm=$snm"
            fi
        fi
    fi
done
echo
if [ "$failed" != "0" ]; then
    echo "Error count = $err_count" | tee -a $tempLog
    exit 1
fi
rm -f $temp
