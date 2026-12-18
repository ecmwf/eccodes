#!/bin/sh

# DESCRIPTION: ECC-1641: Assertion failure in grib_to_netcdf for acetone product
# REQUIRES: netcdf ncdump

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1641
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}.nc


input=$my_data/ecc1641.grib
${tools_dir}/grib_to_netcdf -o $temp $input > /dev/null 2>&1
[ -f $temp ]

ncdump -h $temp > /dev/null

rm -f $temp
