#!/bin/sh

# DESCRIPTION: python/example py_bufr_read_tropical_cyclone
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_read_tropical_cyclone
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK
print_python3_info

data_dir="${data_dir}/py_examples/data"


label="bufr_read_tropical_cyclone_p"
fTmp=$TMPDIR/temp.${label}.tmp.txt
#ref=${label}.tmp.ref
#rm -f $fTmp

#We check "asca_1391.bufr". The path is hardcoded in the example
REDIRECT=/dev/null

#Write the key values into a file
#$PYTHON_EXEC py_bufr_read_tropical_cyclone.py >$fTmp
$PYTHON_EXEC py_bufr_read_tropical_cyclone.py >$fTmp

# Check the results
grep -q "Date and time:  18 . 11 . 2015    0 : 0" $fTmp
grep -q "== Member  52" $fTmp

#cat > $ref <<EOF
#EOF
# 
#diff -w $ref $fTmp
#Clean up
#rm -f $ref
rm -f $fTmp
