#!/bin/sh

# DESCRIPTION: python/example py_grib_index
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_index
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK

print_python3_info


TEMP1=$TMPDIR/temp1.grib_index.py.txt
TEMP2=$TMPDIR/temp2.grib_index.py.txt
IDX_FILE=$TMPDIR/temp.grib_index.py.idx

rm -f $IDX_FILE

# First time it will create the index file "my.idx"
$PYTHON_EXEC py_grib_index.py $IDX_FILE > $TEMP1

[ -f "$IDX_FILE" ]

# Second time it will use the file created before
$PYTHON_EXEC py_grib_index.py $IDX_FILE > $TEMP2

# Check output in both cases is the same
diff $TEMP1 $TEMP2

rm -f $IDX_FILE $TEMP1 $TEMP2
