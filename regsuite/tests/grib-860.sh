#!/bin/sh

# DESCRIPTION: GRIB-860: JRA55: Need to use 'paramId' for 'mars.param'

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=860
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.$my_ID.grib1

input=$my_data/jra-55.3054.grib1
grib_check_key_equals $input mars.param,paramId "137 137"

jra_data=${data_dir}/GRIB-460
for g in $jra_data/*; do
   paramID=`${tools_dir}/grib_get -p paramId $g`
   marsPrm=`${tools_dir}/grib_get -p mars.param $g`
   [ "$paramID" = "$marsPrm" ]
done

rm -f $temp
