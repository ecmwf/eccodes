#!/bin/sh

# DESCRIPTION: python/example py_bufr_read_scatterometer
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_read_scatterometer
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK
print_python3_info

data_dir="${data_dir}/py_examples/data"


label="bufr_read_scatterometer_p"
fTmp=$TMPDIR/temp.${label}.tmp.txt
rm -f $fTmp

# We check "asca_1391.bufr". The path is hardcoded in the example
REDIRECT=/dev/null

# Write the key values into a file
$PYTHON_EXEC py_bufr_read_scatterometer.py 2> $REDIRECT > $fTmp

# Check the results
grep -q "Number of values: 2016" $fTmp

# Clean up
rm -f $fTmp
