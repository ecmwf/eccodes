#!/bin/sh

# DESCRIPTION: ECC-804: Extraction of point values in regular Gaussian grid when scanningMode=1

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-804
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

input=$my_data/scanning_mode_reg_gg.grb

${tools_dir}/grib_ls -l 50,50,1 $input > /dev/null

result=`${tools_dir}/grib_get -F%.2f -l 50,50,1 $input | tr -d " "`
[ "$result" = "21.83" ]

#grib_check_key_equals $temp k1,k2 "v1 v2"
#...

rm -f $temp
