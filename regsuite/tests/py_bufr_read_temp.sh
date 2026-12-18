#!/bin/sh

# DESCRIPTION: python/example py_bufr_read_temp
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_read_temp
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK
print_python3_info

data_dir="${data_dir}/py_examples/data"
label="bufr_read_temp_p"

# Define tmp file
fTmp=$TMPDIR/temp.${label}.tmp.txt
rm -f $fTmp

REDIRECT=/dev/null

# Run it. The path to the BUFR file is hardcoded in the example
$PYTHON_EXEC py_bufr_read_temp.py > $fTmp
#cat $fTmp

# Check the results
grep -q "station 16245" $fTmp

# Clean up
rm -f $fTmp
