#!/bin/sh

# DESCRIPTION: ECC-945: Error converting GRIB1 to GRIB2: total precipitation

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-945
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

input=$my_data/tp.grib1
grib_check_key_equals $input timeRangeIndicator 10
${tools_dir}/grib_set -s edition=2 $input $temp

# Old behaviour - different paramId in grib2
#grib_check_key_equals $temp paramId 228228

# Behavious modified by ECC-1298
grib_check_key_equals $temp paramId,stepType '228 accum'


rm -f $temp
