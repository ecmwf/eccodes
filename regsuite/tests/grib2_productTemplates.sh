#!/bin/sh

# DESCRIPTION: GRIB2_ProductDefTemplates: product definition templates
# Related to ECC-1203

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=GRIB2_ProductDefTemplates
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.test.${my_ID}.grib
tempText=$TMPDIR/temp.test.${my_ID}.txt
sample2=$samples_dir/GRIB2.tmpl

if [ ! -d "$defs_dir" ]; then
    regsuite_skip "No definitions dir found (perhaps MEMFS)"
fi

# TODO: Add 62 and 63
# Removed 34 as it was buggy (2024.01)
# Removed 44 as it is deprecated by wMO (2024.01)
pdtns="
0 1 2 3 4 5 6 7 8 9 10
11 12 13 14 15 20
30 31 32 35
33  40 41 42 43
 45 46 47 48 49 
53 54 55 56 57 58 59 60 61
 67 68 70 71 72 73
76 77 78 79 80 81 82 83
84 85 
254 1000 1001 
"

# Exclude for now --- still work in progress
# 88 local time

pdtns_tested=""
for pdtn in $pdtns; do
    if [ -f "$defs_dir/grib2/template.4.$pdtn.def" ]; then
        EXTRA_KEY=''
        case $pdtn in
            3|4|13|14)       EXTRA_KEY='numberOfForecastsInTheCluster=1';;
            30|31|311|32|35) EXTRA_KEY='numberOfContributingSpectralBands=1';;
            51|91)           EXTRA_KEY='numberOfCategories=1';;
            53)              EXTRA_KEY='numberOfPartitions=1';;
            88)              EXTRA_KEY='numberOfForecastsUsedInLocalTime=1';;
            57|58|67|68)     EXTRA_KEY='numberOfDistributionFunctionParameters=1';;
            8|9|10|11|12|13|14|34|42|43|46|47|61|67|68|72|73|78|79|82|83|84|85|87|91|1001|1101)
                EXTRA_KEY='numberOfTimeRange=1';;
        esac

        ${tools_dir}/grib_set -s productDefinitionTemplateNumber=$pdtn,$EXTRA_KEY $sample2 $tempGrib
        
        # Check MARS keys
        ${tools_dir}/grib_ls -j -m $tempGrib > $tempText
        ref=$my_ref/mars.grib2.PDTN.$pdtn.ref
   #cp $tempText $ref
        diff $ref $tempText

        # Check dump: Remove the filename which is the first line of output
        ${tools_dir}/grib_dump -Oa $tempGrib | sed 1d > $tempText
        grep -q '7777 = 7777' $tempText
        ref=$my_ref/dump.grib2.PDTN.$pdtn.ref
   #cp $tempText $ref
        diff -w $ref $tempText

        
        pdtns_tested=${pdtns_tested}" $pdtn"
    fi
done

echo "Carried out tests on PDTNs: "
echo "$pdtns_tested" | fold -s -w 40

rm -f $tempGrib $tempText
