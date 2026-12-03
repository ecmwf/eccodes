#!/bin/sh

# DESCRIPTION: GRIB-803: Python grib_index_release does not close the file (Part 2)
# REQUIRES: python
# Also ECC-440
# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=803-2
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$this_test.grib
input=$samples_dir/GRIB2.tmpl

export ECCODES_DIR=$WORK
print_python3_info

$PYTHON_EXEC grib-803-test2.py $input

rm -f $temp
