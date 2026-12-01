#!/bin/sh

# DESCRIPTION: GRIB-1017: Date incorrect for 4v monthly means

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-1017
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/test.temp.${my_ID}

# mnth 4v
input=$my_data/msg01.2745_4vsf_mnth_201601_t2.grib1
grib_check_key_equals $input mars.date "20160101"

# moda 4v
input=$my_data/2745_4csf_moda_201601_tp.grib1
res=`${tools_dir}/grib_get -m $input`
[ "$res" = "g sfc 228.128 ea 4v moda 2745 20160101" ]

input=$my_data/2445_acsf_moda_201601_tp.grib1
grib_check_key_equals $input validityDate,validityTime "20160101 600"

rm -f $temp
