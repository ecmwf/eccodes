#!/bin/sh

# DESCRIPTION: python/example py_grib_get_message_offset
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_get_message_offset
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK
print_python3_info


label="get_message_offset_p"
fTmp1=$TMPDIR/${label}.1.tmp
fTmp2=$TMPDIR/${label}.2.tmp

data_dir="${data_dir}/py_examples/data"
input=${data_dir}/mixed.grib

$PYTHON_EXEC py_grib_get_message_offset.py $input > $fTmp1
${tools_dir}/grib_get -p offset:i $input > $fTmp2
diff $fTmp1 $fTmp2

rm -f $fTmp1 $fTmp2
