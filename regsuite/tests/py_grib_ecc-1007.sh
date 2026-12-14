#!/bin/sh

# DESCRIPTION: ECC-1007: Python3 interface for eccodes cannot write large arrays
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_ecc-1007
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK
print_python3_info

REDIRECT=/dev/null
OUTPUT=$TMPDIR/temp.py_grib_ecc-1007.grib
$PYTHON_EXEC py_grib_ecc-1007.py $OUTPUT
${tools_dir}/grib_dump $OUTPUT > /dev/null

rm -f $OUTPUT
