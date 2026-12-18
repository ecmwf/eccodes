#!/bin/sh

# DESCRIPTION: python/example py_bufr_read_sample
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_read_sample
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK
$PYTHON_EXEC --version
data_dir="${data_dir}/py_examples/data"

label="bufr_read_sample_test_p"
temp1=$TMPDIR/temp1.${label}".txt"
temp2=$TMPDIR/temp2.${label}".txt"

$PYTHON_EXEC py_bufr_read_sample.py ${samples_dir}/BUFR3.tmpl > $temp1
$PYTHON_EXEC py_bufr_read_sample.py ${samples_dir}/BUFR4.tmpl > $temp2

# Check output
kvpairs='
   unexpandedDescriptors=307080
   blockNumber=MISSING
   horizontalVisibility=MISSING
   #3#cloudType=MISSING'

for kv in $kvpairs; do
    grep -q $kv $temp1
    grep -q $kv $temp2
done

# Clean up
rm -f $temp1 $temp2
