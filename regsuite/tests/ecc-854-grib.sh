#!/bin/sh

# DESCRIPTION: ECC-854 & ECC-1435: MARS: add soil level and layer with correct mapping for mars 'level'

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-854
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# This GRIB has typeOfFirstFixedSurface = 151 and typeOfSecondFixedSurface = 151
input=$my_data/efas.soil.grib2
grib_check_key_equals $input level,topLevel,bottomLevel,mars.levelist,mars.levtype "1 0 1 1 sol"

# ECC-1435
input=${samples_dir}/reduced_gg_pl_32_grib2.tmpl
ltypes="151 152 114"
for lt in $ltypes; do
    ${tools_dir}/grib_set -s \
      typeOfFirstFixedSurface=$lt,typeOfSecondFixedSurface=$lt,topLevel=3,bottomLevel=5 \
    $input $temp
    grib_check_key_equals $temp mars.levelist,levtype '5 sol'
done



rm -f $temp
