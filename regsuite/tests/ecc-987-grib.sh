#!/bin/sh

# DESCRIPTION: ECC-987: MARS: new class for CARRA/CERRA

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-987
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
# Sample files should have a local section
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/gg_sfc_grib2.tmpl

test_class()
{
    sample=$1
    abbrev=$2
    code=$3

    ${tools_dir}/grib_set -s class=$abbrev $sample $temp
    grib_check_key_equals $temp marsClass,class:i "$abbrev $code"

    ${tools_dir}/grib_set -s class=$code   $sample $temp
    grib_check_key_equals $temp marsClass,class:i "$abbrev $code"
}

test_class $sample1 rr 37
test_class $sample2 rr 37


rm -f $temp
