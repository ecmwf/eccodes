#!/bin/sh

# DESCRIPTION: python/example py_grib_get_keys
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_get_keys
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK
print_python3_info

label="py_grib_get_keys"
temp1=$TMPDIR/temp.$label.1.out
temp2=$TMPDIR/temp.$label.2.out

$PYTHON_EXEC py_grib_get_keys.py > $temp1

# Rerun test with no type-check decorator (See GRIB-51)
export ECCODES_PYTHON_NO_TYPE_CHECKS=1
$PYTHON_EXEC py_grib_get_keys.py > $temp2
diff $temp1 $temp2

# Rerun with ECCODES_PYTHON_ENABLE_TYPE_CHECKS
export ECCODES_PYTHON_ENABLE_TYPE_CHECKS=1
$PYTHON_EXEC py_grib_get_keys.py > $temp2
diff $temp1 $temp2


rm -f $temp1 $temp2
