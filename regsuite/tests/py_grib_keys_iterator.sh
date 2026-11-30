#!/bin/sh

# DESCRIPTION: python/example py_grib_keys_iterator
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_keys_iterator
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK
print_python3_info

TEMP1=$TMPDIR/temp1.$my_ID

$PYTHON_EXEC py_grib_keys_iterator.py 2> $TEMP1 > $TEMP1
#cat $TEMP1
grep -q "edition = 1" $TEMP1
grep -q "dataDate = 20080206" $TEMP1
grep -q "shortName = swh" $TEMP1
grep -q "gridType = reduced_ll" $TEMP1

rm -f $TEMP1

