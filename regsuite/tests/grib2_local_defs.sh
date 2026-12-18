#!/bin/sh

# DESCRIPTION: GRIB2_LocalDefs for ECMWF

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=GRIB2_LocalDefs
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# Pick a sample that already has a local section
sample2=$samples_dir/reduced_gg_pl_32_grib2.tmpl


lds=$(ls $defs_dir/grib2/local.98.[0-9]* | awk -F. '{print $3}' | sort -n)
for ld in $lds; do
    # For local defn 300 see ECC-1440
    if [ $ld -gt 0 -a $ld -ne 300 ]; then
    #if [ $ld -gt 0 ]; then
        #echo "Doing local def $ld ...."
        ${tools_dir}/grib_set -s localDefinitionNumber=$ld $sample2 $temp
        grib_check_key_equals $temp localDefinitionNumber $ld
        ${tools_dir}/grib_dump -Op section_2 $temp >/dev/null
    fi
done

# Check 300 is deprecated
set +e
${tools_dir}/grib_set -s localDefinitionNumber=300 $sample2 $temp 2>/dev/null
status=$?
set -e
[ $status -ne 0 ]


rm -f $temp
