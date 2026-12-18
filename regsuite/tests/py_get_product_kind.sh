#!/bin/sh

# DESCRIPTION: python/example py_get_product_kind
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_get_product_kind
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK
$PYTHON_EXEC --version

data_dir="${data_dir}/py_examples/data"

label="get_product_kind_p"
fTmp=$TMPDIR/temp.${label}.data
fOut=$TMPDIR/temp.${label}.out
fRef=$TMPDIR/temp.${label}.ref

# Create a file containing both GRIB and BUFR messages
cat ${data_dir}/sample.grib2 ${data_dir}/bufr/syno_multi.bufr >$fTmp

$PYTHON_EXEC py_get_product_kind.py $fTmp >$fOut

cat > $fRef <<EOF
product:  GRIB
product:  BUFR
product:  BUFR
product:  BUFR
EOF

diff ${fRef} ${fOut}

rm -f ${fTmp} ${fRef} ${fOut}
