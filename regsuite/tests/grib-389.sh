#!/bin/sh

# DESCRIPTION: GRIB-389: grib tools: Provide option to process the input file after a given offset

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-389
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

file=${data_dir}/py_examples/data/test.grib1

result=`$tools_dir/grib_get -wcount=1 -p dataType $file`
[ "$result" = "4g" ]

result=`$tools_dir/grib_get -X 7695826 -wcount=1 -p dataType $file 2>/dev/null` 
[ "$result" = "fc" ]

$tools_dir/grib_get_data -X 50000000 $file >/dev/null
$tools_dir/grib_ls       -X 50000000 $file >/dev/null
$tools_dir/grib_dump     -X 50000000 $file >/dev/null
