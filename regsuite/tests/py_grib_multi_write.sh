#!/bin/sh

# DESCRIPTION: py_grib_multi_write
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_grib_multi_write
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
tempOut=$TMPDIR/temp.test.${my_ID}.out
tempRef=$TMPDIR/temp.test.${my_ID}.ref

export ECCODES_DIR=$WORK

print_python3_info

# Output hard coded inside Python script
output=$TMPDIR/temp.out.py_grib_multi_write.grib
$PYTHON_EXEC py_grib_multi_write.py $output  >/dev/null

count=`${tools_dir}/grib_count $output`
[ $count -eq 1 ]

${tools_dir}/grib_get -p stepRange $output > $tempOut
cat > $tempRef << EOF
12
24
36
48
60
72
84
96
108
120
EOF

diff $tempRef $tempOut

rm -f $output $tempRef $tempOut
