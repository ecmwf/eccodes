#!/bin/sh

# DESCRIPTION: ECC-872: Step should be set to endStep, not startStep, in stream wamd, type=fc

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-872
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

input=$my_data/0001_fcwv_wamd_201703_140229.grib1

grib_check_key_equals $input step 12
r=`${tools_dir}/grib_get -n time $input`
[ "$r" = "20170228 1800 h avgid 1-12 1 12 20170301 0600" ]


rm -f $temp
