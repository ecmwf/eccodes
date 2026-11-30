#!/bin/sh

# DESCRIPTION: python/example py_bufr_ecc-448
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_ecc-448
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK

$PYTHON_EXEC --version
data_dir="${data_dir}/py_examples/data"


label="bufr_ecc_448_test_p"
fTmp=$TMPDIR/temp.${label}".tmp.txt"
rm -f $fTmp

REDIRECT=/dev/null

#The bufr file to use 
f=${data_dir}/bufr/syno_1.bufr

#The input ($f) is hardcoded in the example!!!
$PYTHON_EXEC py_bufr_ecc-448.py 2> $REDIRECT > $fTmp

#TODO: check the output
grep -q '#6#cloudType->percentConfidence' $fTmp
grep -q '#2#verticalSignificanceSurfaceObservations->percentConfidence' $fTmp

#Clean up
rm -f $fTmp
