#!/bin/sh

# DESCRIPTION: python/example py_bufr_clone
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_clone
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK

$PYTHON_EXEC --version

data_dir="${data_dir}/py_examples/data"

#Define a common label for all the tmp files
label="bufr_clone_test_p"

fBufrTmp=$TMPDIR/${label}.clone.bufr
rm -f $fBufrTmp

#We clone a bufr file with multiple messages
f=${data_dir}/bufr/syno_1.bufr

REDIRECT=/dev/null

#The input ($f) and output ($fBufrTmp) are hardcoded in the example!!!  
$PYTHON_EXEC py_bufr_clone.py $fBufrTmp >$REDIRECT 2> $REDIRECT 

#TODO: add more checks

#Compare clone to the original
set +e
${tools_dir}/bufr_compare $f $fBufrTmp >$REDIRECT 2> $REDIRECT 

#Check if clone is different
if [ $? -eq 0 ]; then
   echo "cloning produced identical files " >&2
   exit 1
fi

set -e

#Clean up
rm -f ${fBufrTmp}
