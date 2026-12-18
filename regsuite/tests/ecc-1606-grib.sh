#!/bin/sh

# DESCRIPTION: ECC-1606: GRIB2 CCSDS: Corrupted data after changing bitsPerValue

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1606
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
input=$my_data/272_24.grib

${tools_dir}/grib_set -r -s packingType=grid_ccsds,bitsPerValue=14 $input $temp

${tools_dir}/grib_compare -c data:n $input $temp

grib_check_key_equals $temp packingType grid_ccsds
grib_check_key_equals $temp  decimalScaleFactor,bitsPerValue '0 14'
grib_check_key_equals $temp  section7Length '204871'


rm -f $temp
