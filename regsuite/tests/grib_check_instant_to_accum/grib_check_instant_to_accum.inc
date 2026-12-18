#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: GRIB: Check conversion of instant to accum fields

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=GRIB_instant_to_accum
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempInstant=$TMPDIR/temp.${my_ID}.instant.grib2
tempAccumul=$TMPDIR/temp.${my_ID}.accum.grib2
BLACK="totalLength,section4Length,productDefinitionTemplateNumber,typeOfStatisticalProcessing"

sample=$samples_dir/GRIB2.tmpl

paramIdFile="${defs_dir}/grib2/paramId.def"
if [ ! -f "$paramIdFile" ]; then
    regsuite_skip "No definitions file found (perhaps MEMFS was enabled)"
fi
PIDS=$(grep "^'" $paramIdFile | awk -F= '{print $1}' | tr -d "'" )

set +e
count=0
failures=0
for p in $(regsuite_part $PIDS); do
    #echo Doing $p ...
    rm -f $tempInstant $tempAccumul
    ${tools_dir}/grib_set -M -s paramId=$p $sample $tempInstant 2>/dev/null
    status=$?
    if [ $status -eq 0 ]; then
        ${tools_dir}/grib_set -M -s stepType=accum $tempInstant $tempAccumul 2>/dev/null
        status=$?
        if [ $status -eq 0 ]; then
            count=$(( count + 1 ))
            ${tools_dir}/grib_compare -b $BLACK $tempInstant $tempAccumul
            status=$?
            if [ $status -ne 0 ]; then
                failures=$(( failures + 1 ))
            fi
        fi
    fi
done
set -e

if [ $failures -gt 0 ]; then
    echo "Failures count = $failures (total=$count)"
    exit 1
fi
echo
echo "Checked $count parameters. All OK"
rm -f $tempInstant $tempAccumul
