#!/bin/sh

# DESCRIPTION: python/example py_bufr_read_synop
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_read_synop
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK

print_python3_info

data_dir="${data_dir}/py_examples/data"
label="bufr_read_synop_test_p"
fTmp=$TMPDIR/temp.${label}.txt
rm -f $fTmp

# We check "syno_multi.bufr". The path is hardcoded in the example

# Write the values into a file and compare with reference
$PYTHON_EXEC py_bufr_read_synop.py 2> /dev/null > $fTmp

echo ' TODO: check the output ..... '
#cat  $fTmp

# Clean up
rm -f $fTmp
