#!/bin/sh

# DESCRIPTION: python/example py_bufr_keys_iterator
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_keys_iterator
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK

$PYTHON_EXEC --version
data_dir="${data_dir}/py_examples/data"


label="bufr_keys_iterator_test_p"
fTmp=$TMPDIR/temp.${label}.tmp.txt
rm -f $fTmp

REDIRECT=/dev/null

# The bufr file to use
f=${data_dir}/bufr/syno_1.bufr
$PYTHON_EXEC py_bufr_keys_iterator.py $f 2> $REDIRECT > $fTmp

# Check the output
grep -q 'ident' $fTmp
grep -q '#6#cloudType->percentConfidence' $fTmp
grep -q '#2#verticalSignificanceSurfaceObservations->percentConfidence' $fTmp

# Clean up
rm -f $fTmp
