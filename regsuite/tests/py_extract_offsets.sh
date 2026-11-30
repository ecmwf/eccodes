#!/bin/sh

# DESCRIPTION: py_extract_offsets
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_extract_offsets
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK

set +u
print_python3_info
set -u

data_dir="${data_dir}/py_examples/data"
temp=$TMPDIR/temp.$my_ID.txt


# Write the values into a file and compare with reference
f=${data_dir}/v.grib2
base=`basename $f`
$PYTHON_EXEC py_extract_offsets.py $f > $temp
diff ${my_ref}/offsets.$base.ref $temp

f=${data_dir}/bufr/aeolus_wmo_26.bufr
base=`basename $f`
$PYTHON_EXEC py_extract_offsets.py $f > $temp
diff ${my_ref}/keys.$base.ref $temp


#Clean up
rm -f $temp
