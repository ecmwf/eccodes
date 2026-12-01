#!/bin/sh

# DESCRIPTION: python/example py_grib_count_messages
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_count_messages
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK
print_python3_info


TEMP1=$TMPDIR/temp1.$$

$PYTHON_EXEC py_grib_count_messages.py 2> $TEMP1 > $TEMP1
#cat $TEMP1
grep -q "processing message number 38" $TEMP1
grep -q "There are 684, average is 95984.8, min is 54456.4, max is 103275" $TEMP1

rm -f $TEMP1
