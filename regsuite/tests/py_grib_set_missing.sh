#!/bin/sh

# DESCRIPTION: python/example py_grib_set_missing
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_set_missing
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


REDIRECT=/dev/null
OUTPUT=$TMPDIR/out.$my_ID.grib
$PYTHON_EXEC py_grib_set_missing.py $OUTPUT 2> $REDIRECT > $REDIRECT
x=`${tools_dir}/grib_get -p scaleFactorOfFirstFixedSurface,scaledValueOfFirstFixedSurface $OUTPUT`
[ "$x" = "MISSING MISSING" ]

rm -f $OUTPUT
