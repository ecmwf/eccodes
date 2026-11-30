#!/bin/sh

# DESCRIPTION: ECC-728: update standard_name (cfName) of ocean parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-728
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# This table stores 2 columns (TAB separated)
#   paramId 
#   the expected cf standard_name
INPUT=$my_data/table.tsv
c=0
t=0
while IFS='' read -r line || [[ -n "$line" ]]; do
    #echo "Text read from file: $line"
    if [ -z "$line" ]; then
        continue # length of line is zero
    fi
    set $line
    pid=$1
    cfn=$2

    # Some parameters only have a GRIB1 rep, some only GRIB2
    # So the grib_set can legitimately fail
    set +e
    ${tools_dir}/grib_set -s paramId=$pid $sample1 $temp >/dev/null 2>&1
    if [ $? -eq 0 ]; then
        #echo "Processing GRIB1: $pid $cfn ..."
        res=`${tools_dir}/grib_get -p cfName $temp`
        if [ "$cfn" != "$res" ]; then echo FAILED; exit 1; fi
        t=`expr $t + 1`
    fi
    ${tools_dir}/grib_set -s paramId=$pid $sample2 $temp >/dev/null 2>&1
    if [ $? -eq 0 ]; then
        #echo "Processing GRIB2: $pid $cfn ..."
        res=`${tools_dir}/grib_get -p cfName $temp`
        if [ "$cfn" != "$res" ]; then echo FAILED; exit 1; fi
        t=`expr $t + 1`
    fi
    set -e
    c=`expr $c + 1`
done < "$INPUT"

#echo DONE. Count=$c, Tested=$t

rm -f $temp
