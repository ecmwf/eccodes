#!/bin/sh

# DESCRIPTION: ECC-909: monthly means monthlyVerificationTime

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-909
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# Sample files with a local ECMWF section i.e. MARS keys
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/gg_sfc_grib2.tmpl

streams="edmo ewmo moda wamd"

test_streams()
{
    sample=$1
    for strm in $streams; do
        ${tools_dir}/grib_set -s stream=$strm,type=an $sample $temp
        grib_check_key_equals $temp monthlyVerificationTime 0
        ${tools_dir}/grib_set -s stream=$strm,type=fc $sample $temp
        grib_check_key_equals $temp monthlyVerificationTime 0
    done
}

test_streams $sample1
test_streams $sample2

rm -f $temp
