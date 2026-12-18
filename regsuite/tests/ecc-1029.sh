#!/bin/sh

# DESCRIPTION: ECC-1029: Python3 bindings: Type checks on function arguments should be disabled by default
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1029
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}.txt
tempLog=$TMPDIR/temp.test.${my_ID}.errs
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# export PYTHONPATH=$python_dir
export ECCODES_DIR=$WORK
$PYTHON_EXEC --version

# --------------------
# Type checks disabled
# --------------------
unset ECCODES_PYTHON_ENABLE_TYPE_CHECKS
cat > $temp << EOF
import eccodes
eccodes.codes_grib_new_from_file('rust')
EOF

# cat $temp
set +e
$PYTHON_EXEC $temp 2>$tempLog
stat=$?
set -e
[ $stat -ne 0 ]
grep -q "TypeError: initializer for ctype 'FILE \*' must be a cdata pointer, not str" $tempLog

# --------------------
# With checks enabled
# --------------------
export ECCODES_PYTHON_ENABLE_TYPE_CHECKS=1
set +e
$PYTHON_EXEC $temp 2>$tempLog
stat=$?
set -e
grep -q "AssertionError: Parameter 'fileobj' should be of type IOBase (instead of str)" $tempLog


rm -f $tempLog $temp
