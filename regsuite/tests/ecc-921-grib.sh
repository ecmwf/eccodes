#!/bin/sh

# DESCRIPTION: ECC-921: Add backward compatibility GRIB1 to 10fgg10

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-921
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# GRIB1
$tools_dir/grib_set -s paramId=131100 $sample1 $temp
grib_check_key_equals $temp table2Version,indicatorOfParameter '131 100'

$tools_dir/grib_set -s edition=2 $temp $temp.2
grib_check_key_equals $temp.2 paramId,discipline,parameterCategory,parameterNumber "131100 0 2 22"


rm -f $temp
rm -f $temp.2
