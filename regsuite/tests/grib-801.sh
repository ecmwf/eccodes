#!/bin/sh

# DESCRIPTION: GRIB-801: Lat/lon iterator: Divide by zero when Ni==1

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=801
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/$this_test.txt
reference=$my_ref/one_point.ref
input=$my_data/one_point.grib1

$tools_dir/grib_get_data $input > $temp
diff $reference $temp 

rm -f $temp
