#!/bin/sh


# DESCRIPTION: python/example py_bufr_set_keys
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_set_keys
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK
$PYTHON_EXEC --version

data_dir="${data_dir}/py_examples/data"


label="bufr_set_keys_test_p"
fBufrTmp=$TMPDIR/temp.${label}.bufr
rm -f $fBufrTmp

#The bufr file to change
f=${data_dir}/bufr/syno_multi.bufr

REDIRECT=/dev/null

#The input ($f) and output ($fBufrTmp) are hardcoded in the f90 example!!! 
$PYTHON_EXEC py_bufr_set_keys.py $fBufrTmp > $REDIRECT

#Compare modified to the original
set +e
${tools_dir}/bufr_compare $f $fBufrTmp 1>$REDIRECT 2> $REDIRECT

#Check if modified is different
if [ $? -eq 0 ]; then
   echo "setting keys produced identical files " >&2
   exit 1
fi

set -e

#Check if modified has the same number of messages
[ `${tools_dir}/bufr_count $f` -eq `${tools_dir}//bufr_count ${fBufrTmp}` ]

#Clean up
rm -f $fBufrTmp
