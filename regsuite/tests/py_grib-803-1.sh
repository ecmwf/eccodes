#!/bin/sh

# DESCRIPTION: GRIB-803: Python grib_index_release does not close the file (Part 1)
# DISABLED: disabled in the original regression suite
# REQUIRES: python
# Also ECC-440

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=803-1
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp1=$TMPDIR/temp.$this_test.1.grib
temp2=$TMPDIR/temp.$this_test.2.grib
input=$samples_dir/GRIB2.tmpl

export ECCODES_DIR=$WORK

# This is one way of fixing this test to pass. Also see ECC-411
# Not needed anymore as 0 is now the default. See ECC-440
# export ECCODES_FILE_POOL_MAX_OPENED_FILES=0

cp $input $temp2
print_python3_info

$PYTHON_EXEC grib-803-test1.py $temp2

rm -f $temp1 $temp2
