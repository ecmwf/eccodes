#!/bin/sh

# DESCRIPTION: python/example py_gts_get_keys
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_gts_get_keys
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

#export PYTHONPATH=$python_dir
#
#if [ "$python_dir" = "NOT FOUND" ]; then
#    echo "THIS TEST HAS BEEN DISABLED! No python bindings installed"
#    exit 0
#fi
#echo "PYTHONPATH  = $PYTHONPATH"
export ECCODES_DIR=$WORK
$PYTHON_EXEC --version


# Define a common label for all the tmp files
label="gts_get_keys_test_p"

# Define tmp file
fTmp=$TMPDIR/temp.${label}.txt
rm -f $fTmp

# Write the key values into a file
$PYTHON_EXEC py_gts_get_keys.py > $fTmp

# Check the results
grep -q "message: 300" $fTmp
c=`grep -c "CCCC: KWBC" $fTmp`
[ $c -eq 211 ]

#Clean up
rm -f $fTmp
