#!/bin/sh

# DESCRIPTION: GRIB-663: Support for HDF5 headers

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=663
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.${my_ID}

################################################
# HDF5 and NetCDF4
################################################
# The netcdf4 data was created using
#   nccopy -k3 b1p9.grib.nc b1p9.grib.netcdf4
# from an existing netcdf3 file
#
cd $my_data

input=b1p9.grib.netcdf4
ref=$my_ref/$input.dump
$tools_dir/grib_dump -O -TA $input > $temp
diff $ref $temp


id=`$tools_dir/grib_get -TA -p identifier $input`
[ "$id" = "HDF5" ]

################################################
# WRAP
#################################################
input=sample.wrap
ref=$my_ref/$input.dump
$tools_dir/grib_dump -O -TA $input > $temp
diff $ref $temp

id=`$tools_dir/grib_get -TA -p identifier $input`
[ "$id" = "WRAP" ]

rm -f $temp
