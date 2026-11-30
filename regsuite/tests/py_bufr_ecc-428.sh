#!/bin/sh

# DESCRIPTION: python/example py_bufr_ecc-428
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_ecc-428
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK

#if [ "$python_dir" = "NOT FOUND" ]; then
#    echo "THIS TEST HAS BEEN DISABLED! No python bindings installed"
#    exit 0
#fi
#echo "Using PYTHONPATH=$PYTHONPATH and ECCODES_DIR=$ECCODES_DIR"
$PYTHON_EXEC --version
data_dir="${data_dir}/py_examples/data"

fTmp=temp.${my_ID}".tmp.txt"
rm -f $fTmp

REDIRECT=/dev/null

# Input has 15 subsets 
f=${data_dir}/bufr/airs_57.bufr
$PYTHON_EXEC py_bufr_ecc-428.py $f default
$PYTHON_EXEC py_bufr_ecc-428.py $f single_element_constant_arrays
$PYTHON_EXEC py_bufr_ecc-428.py $f multi_element_constant_arrays

#Clean up
rm -f $fTmp
