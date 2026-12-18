#!/bin/sh

# DESCRIPTION: ECC-652: New parameters for CAMS chemistry schemes: new species (table 217)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-652
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

for pid in `seq 217057 217206`; do
    ${tools_dir}/grib_set -s paramId=$pid $sample2 $temp
    grib_check_key_equals $temp units 'kg kg**-1'
done

rm -f $temp
