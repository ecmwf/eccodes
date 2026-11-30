#!/bin/sh

# DESCRIPTION: python/example py_bufr_read_header
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_read_header
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK

$PYTHON_EXEC --version

data_dir="${data_dir}/py_examples/data"

#-----------------------------------------------------
# Test reading the header from a BUFR
# file with multiple messages
#----------------------------------------------------
f=${data_dir}/bufr/syno_multi.bufr
fRef=$f".header.ref"
fRes=$TMPDIR/temp.py_bufr_read_header.test.p
rm -f $fRes
REDIRECT=/dev/null

# Write the values into a file and compare with reference
$PYTHON_EXEC py_bufr_read_header.py $f > $fRes

#We compare output to the reference by ignoring the whitespaces
diff -w $fRef $fRes

# Now test reading the header of sample files
$PYTHON_EXEC py_bufr_read_header.py ${samples_dir}/BUFR3_local.tmpl > $REDIRECT
$PYTHON_EXEC py_bufr_read_header.py ${samples_dir}/BUFR4.tmpl       > $REDIRECT
$PYTHON_EXEC py_bufr_read_header.py ${samples_dir}/BUFR4_local_satellite.tmpl > $REDIRECT

#Clean up
rm -f $fRes
