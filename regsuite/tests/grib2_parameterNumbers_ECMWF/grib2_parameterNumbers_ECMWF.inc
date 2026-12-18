#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: Test ECMWF grib2 parameter numbers

# Always source the include script
. ./include

this_test=grib2_parameterNumbers_ECMWF

set +e
verbose=0
sample2=$samples_dir/GRIB2.tmpl
paramIdFile="${defs_dir}/grib2/localConcepts/ecmf/paramId.def"
if [ ! -f "$paramIdFile" ]; then
    regsuite_skip "No definitions file found (perhaps MEMFS was enabled)"
fi

tempIn=$TMPDIR/temp.$this_test.output.grib
tempOut=$TMPDIR/temp.$this_test.input.grib

latest=$($tools_dir/grib_get -p tablesVersionLatest $sample2)
$tools_dir/grib_set -s tablesVersion=$latest $sample2 $tempIn


# This is the FULL list
# PIDS=$(grep "^'" $paramIdFile | awk -F= '{print $1}' | tr -d "'")

# Exclude Experimental products
# Exclude known weird cases
PIDS=$(grep "^'" $paramIdFile | awk -F= '{print $1}' | tr -d "'" | grep -v '^216' | grep -v '^129' |grep -v '^212' | grep -v 228134 | grep -v 228136)

echo -n 'Count of params to test '
echo $PIDS | tr ' ' '\n' | wc -l

failures=0
count=0
for p in $(regsuite_part $PIDS); do
    count=$(( count + 1 ))
    if [ $verbose -eq 1 ]; then echo "$count: Doing $p ..."; fi
    $tools_dir/grib_set -M -s paramId=$p $tempIn $tempOut 2>/dev/null
    status=$?
    if [ $status -ne 0 ]; then
        #echo "Plain call failed. Retry..."
        $tools_dir/grib_set -M -s stepType=accum,paramId=$p $tempIn $tempOut
        status=$?
    fi
    if [ $status -ne 0 ]; then
        echo "Error on $p"
    else
        d=$($tools_dir/grib_get -p discipline $tempOut)
        if [ $d -ne 192 ]; then
          $tools_dir/grib_dump -M -O -p parameterNumber $tempOut | grep 'parameterNumber = .*Unknown code table'
          if [ $? -eq 0 ]; then
             echo "Error: check paramId $p (unknown parameterNumber)"
             $tools_dir/grib_get -p name,units $tempOut
             failures=$(( failures + 1 ))
             #exit 1
             echo
          fi
        fi
    fi
done
rm -f $tempIn $tempOut

if [ $failures -gt 0 ]; then
    echo "Failures count = $failures"
    exit 1
else
    echo "Checked $count parameters. All OK"
fi
