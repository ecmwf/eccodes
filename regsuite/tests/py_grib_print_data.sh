#!/bin/sh

# DESCRIPTION: python/example py_grib_print_data
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_print_data
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK

print_python3_info


TEMP1=$TMPDIR/temp1.$my_ID

# Legacy I/F
$PYTHON_EXEC py_grib_print_data.legacy.py  > $TEMP1
#cat $TEMP1
grep -q "496 values found" $TEMP1
grep -q "average=2.9" $TEMP1
rm -f $TEMP1

$PYTHON_EXEC py_grib_print_data.py  > $TEMP1
#cat $TEMP1
grep -q "496 values found" $TEMP1
grep -q "average=2.9" $TEMP1

rm $TEMP1
