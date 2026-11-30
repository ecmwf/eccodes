#!/bin/sh

# DESCRIPTION: ECC-1717: CRASH: grib_get -p numberOfMissing on invalid GRIB

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1717
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/bad_bitmap.grib
set +e
${tools_dir}/grib_get -p numberOfMissing $input > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ]

grep -q "Inconsistent number of bitmap points" $temp

#...
#${tools_dir}/grib_compare 
#${tools_dir}/grib_get
#${tools_dir}/grib_set
#grib_check_key_equals $temp k1,k2 "v1 v2"
#...

rm -f $temp
