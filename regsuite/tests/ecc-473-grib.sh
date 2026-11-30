#!/bin/sh

# DESCRIPTION: ECC-473: isOctahedral does not work for non-global gaussian grids

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-473
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# See mars request on JIRA issue GRIB-917
input=$my_data/I1D012900000129060069.msg01.small.grib
grib_check_key_equals $input global,isOctahedral "0 1"

input=$my_data/example.grib
grib_check_key_equals $input global,isOctahedral "0 1"

# Orig name: :BA:D:06280000:07070600:0001:.:BEM:51:N:G1:000:016:
input=$my_data/example2.grib
grib_check_key_equals $input global,isOctahedral "0 1"

rm -f $temp
