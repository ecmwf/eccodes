#!/bin/sh

# DESCRIPTION: python/example py_bufr_get_keys
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_get_keys
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK

$PYTHON_EXEC --version
data_dir="${data_dir}/py_examples/data"

label="bufr_get_keys_test_p"
fTmp=$TMPDIR/temp.${label}.tmp.txt
rm -f $fTmp

# We check "syno_multi.bufr". The path is hardcoded in the example
REDIRECT=/dev/null

#Write the key values into a file
$PYTHON_EXEC py_bufr_get_keys.py  2> $REDIRECT > $fTmp

#TODO: check the results

#cat  $fTmp

#Clean up
rm -f $fTmp

