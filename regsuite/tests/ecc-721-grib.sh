#!/bin/sh

# DESCRIPTION: ECC-721: Create a new MARS class for running CAMS Research experiments

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-721
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/gg_sfc_grib2.tmpl

test_class()
{
    sample=$1
    ${tools_dir}/grib_set -s class=cr $sample $temp
    grib_check_key_equals $temp marsClass,class:i "cr 36"

    ${tools_dir}/grib_set -s class=36 $sample $temp
    grib_check_key_equals $temp marsClass,class:i "cr 36"
}

# Sample files should have a local section
test_class $sample1
test_class $sample2

rm -f $temp
