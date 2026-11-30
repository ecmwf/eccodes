#!/bin/sh

# DESCRIPTION: ECC-1503: Set scaleFactor/scaleValue keys to MISSING for params 228007, 228011, 228014

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1503
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl


${tools_dir}/grib_set -s paramId=228007 $sample2 $temp
grib_check_key_equals $temp scaleFactorOfSecondFixedSurface,scaledValueOfSecondFixedSurface 'MISSING MISSING'

${tools_dir}/grib_set -s paramId=228011 $sample2 $temp
grib_check_key_equals $temp scaleFactorOfSecondFixedSurface,scaledValueOfSecondFixedSurface 'MISSING MISSING'

${tools_dir}/grib_set -s paramId=228014 $sample2 $temp
grib_check_key_equals $temp scaleFactorOfFirstFixedSurface,scaledValueOfFirstFixedSurface 'MISSING MISSING'
grib_check_key_equals $temp scaleFactorOfSecondFixedSurface,scaledValueOfSecondFixedSurface 'MISSING MISSING'

rm -f $temp
