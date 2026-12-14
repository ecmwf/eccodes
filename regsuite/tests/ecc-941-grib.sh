#!/bin/sh

# DESCRIPTION: ECC-941: Crash: simple packed GRIB with invalid data section size/bits per value

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-941
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# Expect failure and message on stderr
input=$my_data/bad.bpv30.grib2
set +e
${tools_dir}/grib_get -p min $input 2>$temp
status=$?
set -e
# 243 means 'Decoding invalid' (256-13)
[ $status -eq 243 ]

grep -q "Data section size mismatch" $temp

rm -f $temp
