#!/bin/sh

# DESCRIPTION: ECC-1042: Python3 interface writes integer arrays incorrectly
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_ecc-1042
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK
print_python3_info

#REDIRECT=/dev/null
#OUTPUT=temp.py_grib_ecc-1042.grib
$PYTHON_EXEC py_grib_ecc-1042.py

#rm -f $OUTPUT
