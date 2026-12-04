#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: Test WMO grib2 parameter numbers

# Always source the include script
. ./include

this_test=grib2_parameterNumbers_WMO

verbose=0
sample2=$samples_dir/GRIB2.tmpl
paramIdFile="${defs_dir}/grib2/paramId.def"
if [ ! -f "$paramIdFile" ]; then
    regsuite_skip "No definitions file found (perhaps MEMFS was enabled)"
fi

tests_running_sequentially=0
if ( set -u; echo "$TESTS_RUNNING_IN_PARALLEL" ) &> /dev/null; then
   echo "Tests are running in parallel"
else
   tests_running_sequentially=1
fi

tempIn=$TMPDIR/temp.$this_test.in.grib
tempOut=$TMPDIR/temp.$this_test.out.grib

latest=$($tools_dir/grib_get -p tablesVersionLatest $sample2)
# Note we added some new parameters which have paramCat/Nums NOT in the latest table
#if [ $latest -gt 29 ]; then
#    echo
#    echo "ERROR:  FIX THIS TEST - See params added for ECC-1349. PIDS variable has exclusions!!!"
#    echo
#    exit 1
#fi

$tools_dir/grib_set -s tablesVersion=$latest,centre=0 $sample2 $tempIn


# This is the FULL list (all parameters)
PIDS=$(grep "^'" $paramIdFile | awk -F= '{print $1}' | tr -d "'")
echo -n 'Full count of params = '
echo $PIDS | tr ' ' '\n' | wc -l

# This is the filtered list
# If we added parameters which require a future grib2 tablesVersion
# we must filter them out otherwise the test will fail

# e.g., ECC-2047: New SPP parameters not in tablesVersion 34
# PIDS=$(grep "^'" $paramIdFile | awk -F= '{print $1}' | tr -d "'" |\
#     grep -v -e 260565 -e 260566 )

echo -n 'Filtered count of params = '
echo $PIDS | tr ' ' '\n' | wc -l

tcount=`echo "$PIDS" | wc -l`

set +e
count=0
error_count=0
fatal_count=0
current=0
for p in $(regsuite_part $PIDS); do
    current=`expr $current + 1`
    percent=`expr $current \* 100 / $tcount`
    if [ $tests_running_sequentially -eq 1 ]; then
        echo -ne "##### paramIds (${percent}%)\r"
    fi
    count=$(( count + 1 ))
    if [ $verbose -eq 1 ]; then echo "$count: Doing $p ..."; fi
    $tools_dir/grib_set -M -s paramId=$p $tempIn $tempOut 2>/dev/null
    if [ $? -ne 0 ]; then
        # Main reason for failure is chemical species, key=constituentType
        # This is a temporary fix
        #$tools_dir/grib_set -M -s productDefinitionTemplateNumber=40,paramId=$p $tempIn $tempOut 2>/dev/null
        #if [ $? -ne 0 ]; then
            echo "FATAL: Could not set paramId to $p"
            fatal_count=$(( fatal_count + 1 ))
        #fi
    else
        $tools_dir/grib_dump -M -O -p parameterNumber $tempOut | grep -q 'parameterNumber = .*Unknown code table'
        status=$?

        if [ $p -eq "260703" ] || [ $p -eq "260704" ]; then
            if [ $status -ne 0 ]; then
                # ECC-2330
                # We filter them out for now.
                # Reenable tests when the WMO tables are updated
                # (210099 and 210100 are in the WMO tables since tablesVersion=38)
                echo "Error: check paramId $p (unknown parameterNumber). Please consider to reenable this test when the WMO tables are updated"
                error_count=$(( error_count + 1 ))
            fi
        else
            if [ $status -eq 0 ]; then
                echo "Error: check paramId $p (unknown parameterNumber)"
                error_count=$(( error_count + 1 ))
            fi
        fi
    fi
done
rm -f $tempIn $tempOut
echo

if [ $fatal_count -eq 0 -a $error_count -eq 0 ]; then
    echo "Checked $count parameters. All OK"
else
    echo "Num fatals: $fatal_count"
    echo "Num errors: $error_count"
    exit 1
fi
