#!/bin/sh

# DESCRIPTION: ECC-518: grib_to_netcdf: support deflate option for netCDF-4 output formats
# REQUIRES: netcdf nccmp

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-518
this_test=$my_ID
my_data=${data_dir}/Grib2NetCdf  # Use some other dir
my_ref=${ref_dir}/${this_test}

temp1=$TMPDIR/temp1.test.${my_ID}
temp2=$TMPDIR/temp2.test.${my_ID}
temp3=$TMPDIR/temp3.test.${my_ID}

input=$my_data/CO2_Mars_Retrieval.grib2
# Check with no compression
${tools_dir}/grib_to_netcdf -k3 -o $temp1 $input >/dev/null
# Set chunking and compression level of 5
${tools_dir}/grib_to_netcdf -k3 -s -d5 -o $temp2 $input >/dev/null
# Set chunking and compression level of 9
${tools_dir}/grib_to_netcdf -k3 -s -d9 -o $temp3 $input >/dev/null

# Compare meta-data and data
nccmp -m $temp1 $temp2
nccmp -d $temp1 $temp2
nccmp -m $temp1 $temp3
nccmp -d $temp1 $temp3

# Check sizes. The higher the compression level, the smaller the output
size1=`wc -c < $temp1`
size2=`wc -c < $temp2`
size3=`wc -c < $temp3`
[ $size1 -gt $size2 ]
[ $size2 -gt $size3 ]

# Clean
rm -f $temp1 $temp2 $temp3
