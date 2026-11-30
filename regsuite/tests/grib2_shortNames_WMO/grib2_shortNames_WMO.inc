#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: Test WMO grib2 shortNames

# Always source the include script
. ./include

set +e
this_test=shortNames_WMO
temp=$TMPDIR/temp.$this_test.grib
tempLog=$TMPDIR/temp.$this_test.log


# Unset the typeOfFirstFixedSurface to cater for parameters which differ in only this key
# e.g., tp and tpfa
sample2=$TMPDIR/temp.$this_test.tmpl

latest=$($tools_dir/grib_get -p tablesVersionLatest $samples_dir/GRIB2.tmpl)

$tools_dir/grib_set -s typeOfFirstFixedSurface=255,tablesVersion=$latest $samples_dir/GRIB2.tmpl $sample2

rm -f $tempLog

failed=0
tests_running_sequentially=0
if ( set -u; echo "$TESTS_RUNNING_IN_PARALLEL" ) &> /dev/null; then
   echo "Tests are running in parallel"
else
   tests_running_sequentially=1
fi

#echo "Using definitions dir = ${defs_dir}"

# Check all WMO shortNames in GRIB2
#########################################
all_shorts=`grep "'.*=" ${defs_dir}/grib2/shortName.def | sed -e 's/ = {//' -e "s:'::g"`
count=`echo "$all_shorts" | wc -l`
echo "Checking $count WMO shortNames for grib edition 2 ..." | tee -a $tempLog
current=0
warning=0
for sn in $(regsuite_part $all_shorts); do
    current=`expr $current + 1`
    percent=`expr $current \* 100 / $count`
    if [ $tests_running_sequentially -eq 1 ]; then
        echo -ne "##### shortNames (${percent}%)\r"
    fi
    $tools_dir/grib_set -s shortName=$sn $sample2 $temp 2> /dev/null
    if [ $? -eq 0 ]; then
        set `$tools_dir/grib_get -M -p shortName $temp`
        if [ "$1" != "$sn" ]; then
            pid=$( $tools_dir/grib_get -M -p paramId $temp )
            if [ "$1" = "unknown" ]; then
                failed=1
                echo "ERROR: wmo shortName test grib2: Check '$sn' (pid=$pid)" | tee -a $tempLog
            fi
            echo "WARNING: wmo shortName test grib2: Check $sn (got $1, pid=$pid)" | tee -a $tempLog
            warning=$((warning + 1))
        fi
    fi
done
echo

if [ $failed -ne 0 ]; then
    exit 1
fi
if [ $warning -ne 0 ]; then
    echo "OK. No errors but num warnings = $warning" | tee -a $tempLog
fi

rm -f $temp
rm -f $sample2
