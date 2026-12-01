#!/bin/sh

# DESCRIPTION: ECC-722: EFAS streams for MARS

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-722
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/gg_sfc_grib2.tmpl

streams="efas efse efcl wfas"

test_streams()
{
    sample=$1
    for strm in $streams; do
        ${tools_dir}/grib_set -s stream=$strm $sample $temp
        grib_check_key_equals $temp marsStream $strm
    done
}

# Sample files should have a local section
test_streams $sample1
test_streams $sample2

rm -f $temp
