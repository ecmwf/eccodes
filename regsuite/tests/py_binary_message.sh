#!/bin/sh

# DESCRIPTION: python/example py_binary_message
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_binary_message
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

data_dir=${data_dir}/py_examples/data
INPUT=${data_dir}/tigge_pf_ecmwf.grib2
OUTPUT=$TMPDIR/temp.binary_message.grib


export ECCODES_DIR=$WORK
$PYTHON_EXEC --version

$PYTHON_EXEC py_binary_message.py $INPUT $OUTPUT
${tools_dir}/grib_compare $INPUT $OUTPUT
rm -f $OUTPUT

# GRIB-568 corrupt grib
# We are expecting the command to fail so must turn off "set -e"
INPUT=${data_dir}/bad.grib
set +e
$PYTHON_EXEC py_binary_message.py $INPUT $OUTPUT 2>/dev/null
status=$?
set -e
# Check command did indeed fail
[ $status != 0 ]
rm -f $OUTPUT
