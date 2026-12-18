#!/bin/sh

# DESCRIPTION: python/example grib_set_pv
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_set_pv
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

#export PYTHONPATH=$python_dir
#if [ "$python_dir" = "NOT FOUND" ]; then
#    echo "THIS TEST HAS BEEN DISABLED! No python bindings installed"
#    exit 0
#fi

export ECCODES_DIR=$WORK
print_python3_info


OUTPUT=$TMPDIR/temp.$this_test.grib
$PYTHON_EXEC py_grib_set_pv.py $OUTPUT

x=`${tools_dir}/grib_get -p PVPresent,level,numberOfVerticalCoordinateValues $OUTPUT`
[ "$x" = "1 2 122" ]

rm $OUTPUT
