#!/bin/sh

# DESCRIPTION: python/example py_grib_iterator
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_iterator
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK

#$PYTHON_EXEC -c 'import eccodes; print(eccodes.__version__); print(eccodes.bindings_version)'
print_python3_info

data_dir="${data_dir}/py_examples/data"

label="py_grib_iterator"
TEMP1=$TMPDIR/temp1.$label
TEMP2=$TMPDIR/temp2.$label
TEMP3=$TMPDIR/temp3.$label

# Input file with some missing data values
FILE="${data_dir}/reduced_latlon_surface.grib1"

echo "Test the new I/F..."
$PYTHON_EXEC py_grib_iterator.py $FILE  > $TEMP1

echo "Test the old I/F..."
$PYTHON_EXEC py_grib_iterator.legacy.py $FILE > $TEMP1


$PYTHON_EXEC py_grib_iterator_bitmap.py $FILE > $TEMP3
diff $TEMP1 $TEMP3 >/dev/null

# Polar stereographic
FILE="${samples_dir}/polar_stereographic_pl_grib2.tmpl"
$PYTHON_EXEC py_grib_iterator.py $FILE > $TEMP1

$PYTHON_EXEC py_grib_iterator_bitmap.py $FILE > $TEMP3
diff $TEMP1 $TEMP3 >/dev/null

# Clean up
rm -f $TEMP1 $TEMP2 $TEMP3
