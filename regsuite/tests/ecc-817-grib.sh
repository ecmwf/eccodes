#!/bin/sh

# DESCRIPTION: ECC-817: grib_ls for GRIB1 has problems dealing with mars.step when it's unaliased

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-817
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

input=$my_data/0001_acsf_moda_201703_228.small.grib1
grib_check_key_equals $input step,endStep '12 12'

result=`${tools_dir}/grib_get -f -p mars.step,validityDate,validityTime $input`
[ "$result" = "not_found 20170301 600" ]


rm -f $temp
