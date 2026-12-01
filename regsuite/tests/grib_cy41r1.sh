#!/bin/sh

# DESCRIPTION: IFS Cycle 41r1: Model Output Parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=cy41r1
my_data=${data_dir}/cy41r1

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib

# This table copied from the one on
#  https://software.ecmwf.int/wiki/display/USS/Implementation+of+IFS+cycle+41r1
#
input_table=$my_data/params.txt

# The expected columns are as follows
# paramID
# shortName
# name
# GRIB edition
# Component
# Notes
# Dissemination
# Proposed for Catalogue

sample=$sample1

awk -F"\t" '{print $1 "\t" $2 "\t" $3 "\t" $4}' < $input_table | while IFS=$'\t' read param sn name edition; do
# cat $input_table | while IFS=$'\t' read param sn name edition; do
    #echo "Doing |p=$param| |sn=$sn| on |ed=$edition|"
    if [ -z "$param" ]; then
        continue
    fi

    if [ "$edition" = "2" ]; then
        sample=$sample2
    else
        sample=$sample1
    fi


    $tools_dir/grib_set -s paramId=$param $sample $temp 2>/dev/null
    if [ $? -ne 0 ]; then
        echo "ERROR: Cannot do grib_set: paramId=$param edition=$edition" 2>&1
        exit 1
    fi

    res=`$tools_dir/grib_get -p shortName $temp`
    if [ "$res" != "$sn" ]; then
        echo "ERROR: mismatch on shortName: paramId=$param edition=$edition" 2>&1
        exit 1
    fi

    res=`$tools_dir/grib_get -p name $temp`
    if [ "$res" != "$name" ]; then
        echo "ERROR: mismatch on name: paramId=$param edition=$edition" 2>&1
        exit 1
    fi

    res=`$tools_dir/grib_get -p paramId $temp`
    if [ "$res" != "$param" ]; then
        echo "ERROR: mismatch on paramId: paramId=$param edition=$edition" 2>&1
    fi
done


rm -f $temp
