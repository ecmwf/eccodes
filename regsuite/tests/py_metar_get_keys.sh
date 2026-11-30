#!/bin/sh

# DESCRIPTION: python/example py_metar_get_keys
# DISABLED: disabled in the original regression suite
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_metar_get_keys
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

#export PYTHONPATH=$python_dir
export ECCODES_DIR=$WORK
#if [ "$python_dir" = "NOT FOUND" ]; then
#    echo "THIS TEST HAS BEEN DISABLED! No python bindings installed"
#    exit 0
#fi

# In MEMFS mode, metar does not work (no .list and .txt files)
if [ ! -f "$defs_dir/metar/nsd_cccc.txt" ]; then
    regsuite_skip "METAR not supported when MEMFS enabled"
fi

$PYTHON_EXEC --version

data_dir="${data_dir}/py_examples/data"

label="metar_get_keys_test_p"
fTmp=$TMPDIR/temp.${label}.tmp.txt
rm -f $fTmp

REDIRECT=/dev/null

# Write the key values into a file
$PYTHON_EXEC py_metar_get_keys.py 
$PYTHON_EXEC py_metar_get_keys.py 2> $REDIRECT > $fTmp

# Check the results
grep -q "message: 157" $fTmp
count=`grep -c latitude $fTmp`
[ $count -eq 126 ]
count=`grep -c dewPointTemperature $fTmp`
[ $count -eq 133 ]


# Clean up
rm -f $fTmp
