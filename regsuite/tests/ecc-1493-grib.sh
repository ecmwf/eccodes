#!/bin/sh

# DESCRIPTION: ECC-1493: Setting paramId 131074-131077 changes keys not part of definition

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1493
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl


#${tools_dir}/grib_compare 
#${tools_dir}/grib_get

pids="131074 131075 131076 131077"
for p in $pids; do
    ${tools_dir}/grib_set -s paramId=$p $sample2 $temp
    grib_check_key_equals $temp paramId $p
    grib_check_key_equals $temp scaleFactorOfFirstFixedSurface MISSING
    grib_check_key_equals $temp scaledValueOfFirstFixedSurface MISSING
done

rm -f $temp
