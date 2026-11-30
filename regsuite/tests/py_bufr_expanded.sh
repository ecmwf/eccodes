#!/bin/sh

# DESCRIPTION: python/example py_bufr_expanded
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_expanded
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK

$PYTHON_EXEC --version
data_dir="${data_dir}/py_examples/data"

label="bufr_expanded_test_p"
fTmp=$TMPDIR/temp.${label}.tmp.txt
rm -f $fTmp

#-----------------------------------------------------
# Test reading the expanded values
#----------------------------------------------------
#f=${data_dir}/bufr/syno_1.bufr
REDIRECT=/dev/null

#We check "syno_1.bufr". The path is
#hardcoded in the example

#Write the values into a file
$PYTHON_EXEC py_bufr_expanded.py  >$fTmp 2> $REDIRECT 

#TODO: add a better check. It could be compared against the bufrdc
# references.

#Check if there is any output
[ -s ${fTmp} ]

#cat $fTmp 

#Clean up
rm -f ${fTmp}

