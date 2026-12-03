#!/bin/sh

# DESCRIPTION: python/example py_grib_set_keys
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_set_keys
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

#export PYTHONPATH=$python_dir
export ECCODES_DIR=$WORK
#if [ "$python_dir" = "NOT FOUND" ]; then
#    echo "THIS TEST HAS BEEN DISABLED! No python bindings installed"
#    exit 0
#fi
print_python3_info

TEMP=$TMPDIR/temp.py_grib_set_keys.grib
$PYTHON_EXEC py_grib_set_keys.py $TEMP > /dev/null
rm -f $TEMP
