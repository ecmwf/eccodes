#!/bin/sh

# DESCRIPTION: ECC-655: Lightning parameters: provide GRIB2 representation

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-655
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

paramIDs="228050 228051 228052 228053"
for id in $paramIDs; do
    ${tools_dir}/grib_set -s stepType=avg,paramId=$id $sample2 $temp
    grib_check_key_equals $temp discipline,parameterCategory '0 17'
done

rm -f $temp
