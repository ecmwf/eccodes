#!/bin/sh

# DESCRIPTION: ECC-526: typeOfLevel key should include typeOfFirstFixedSurface=10

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-526
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

${tools_dir}/grib_set -s typeOfFirstFixedSurface=1,typeOfSecondFixedSurface=8 $sample2 $temp
grib_check_key_equals $temp typeOfLevel 'entireAtmosphere'

${tools_dir}/grib_set -s typeOfFirstFixedSurface=10 $sample2 $temp
grib_check_key_equals $temp typeOfLevel 'atmosphere'

rm -f $temp
