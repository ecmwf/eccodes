#!/bin/sh

# DESCRIPTION: GRIB-915: grib_compare excluding totalLength
# Also ECC-245 and GRIB-573

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-915
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.$this_test.grib

# Test1
# ----------------------------
file1=$my_data/keith.grib
file2=$my_data/means.grib
${tools_dir}/grib_compare -P -b binaryScaleFactor,referenceValue,P $file1 $file2>/dev/null


# Test2
# ----------------------------
file1=$my_data/msg1.2nd_order.lfpw.grib1
file2=$my_data/msg2.2nd_order.lfpw.grib1

# This should fail but not crash! so check exit code is not 134
set +e
${tools_dir}/grib_compare -b firstOrderValues $file1 $file2>/dev/null
status=$?
set -e
[ $status -eq 1 ]


# Clean up
rm -f $temp
