#!/bin/sh

# DESCRIPTION: python/example py_bufr_attributes
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_attributes
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK
$PYTHON_EXEC --version

#Define a common label for all the tmp files
label="bufr_attributes_test_p"

#Define tmp file
fTmp=$TMPDIR/temp.${label}.tmp.txt
rm -f $fTmp

#We check "syno_multi.bufr". The path is
#hardcoded in the example

REDIRECT=/dev/null

#Write the key values into a file
$PYTHON_EXEC py_bufr_attributes.py  2> $REDIRECT > $fTmp

grep -q "airTemperatureAt2M->percentConfidence: 80" $fTmp
grep -q "airTemperatureAt2M->percentConfidence: 70" $fTmp

#Clean up
rm -f $fTmp

