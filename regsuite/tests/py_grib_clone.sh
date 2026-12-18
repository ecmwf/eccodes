#!/bin/sh

# DESCRIPTION: python/example py_grib_clone
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_clone
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK
print_python3_info

output=$TMPDIR/temp.py_grib_clone.grib
$PYTHON_EXEC py_grib_clone.py $output
rm -f $output
