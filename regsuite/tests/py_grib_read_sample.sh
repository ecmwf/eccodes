#!/bin/sh

# DESCRIPTION: python/example py_grib_read_sample
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_read_sample
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK
print_python3_info


# Define a common label for all the tmp files
label="grib_read_sample_test_p"

# Define tmp files
temp1=$TMPDIR/${label}".tmp1.txt"
temp2=$TMPDIR/${label}".tmp2.txt"

$PYTHON_EXEC py_grib_read_sample.py ${samples_dir}/GRIB1.tmpl > $temp1
$PYTHON_EXEC py_grib_read_sample.py ${samples_dir}/GRIB2.tmpl > $temp2

# Check output
kvpairs='
   bitsPerValue=0
   identifier=GRIB
   stepType=instant
   packingType=grid_simple'

for kv in $kvpairs; do
    grep -q $kv $temp1
    grep -q $kv $temp2
done

# Clean up
rm -f $temp1 $temp2
