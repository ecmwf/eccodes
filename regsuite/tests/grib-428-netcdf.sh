#!/bin/sh

# DESCRIPTION: GRIB-428: grib_to_netcdf file size limit
# REQUIRES: netcdf

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=428
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}




#########################
check_kind_equals()
{
   netcdf_file=$1
   kind=$2
   result=`$ncdump -k $netcdf_file`
   [ "$result" = "$kind" ]
}
#########################

temp=$TMPDIR/temp.${my_ID}

ncdump="ncdump"

netcdf_data_dir=${data_dir}/Grib2NetCdf
input=${netcdf_data_dir}/b1p9.grib

# Default case is netcdf3 large offset
$tools_dir/grib_to_netcdf -o $temp $input >/dev/null
check_kind_equals $temp "64-bit offset"

# Netcdf-3, classic
$tools_dir/grib_to_netcdf -k1 -o $temp $input >/dev/null
check_kind_equals $temp "classic"
$tools_dir/grib_to_netcdf -k classic -o $temp $input >/dev/null
check_kind_equals $temp "classic"


# Netcdf-3, 64-bit offset
$tools_dir/grib_to_netcdf -k2 -o $temp $input >/dev/null
check_kind_equals $temp "64-bit offset"
$tools_dir/grib_to_netcdf -k 64-bit-offset -o $temp $input >/dev/null
check_kind_equals $temp "64-bit offset"


# Note: I am assuming we built with netcdf4 library!
# NetCDF-4 HDF5 format
$tools_dir/grib_to_netcdf -k3 -o $temp $input >/dev/null
check_kind_equals $temp "netCDF-4"
$tools_dir/grib_to_netcdf -k hdf5 -o $temp $input >/dev/null
check_kind_equals $temp "netCDF-4"
$tools_dir/grib_to_netcdf -k netCDF-4 -o $temp $input >/dev/null
check_kind_equals $temp "netCDF-4"

# NetCDF-4 HDF5 format, but using only nc3 data model
$tools_dir/grib_to_netcdf -k4 -o $temp $input >/dev/null
check_kind_equals $temp "netCDF-4 classic model"
$tools_dir/grib_to_netcdf -k hdf5-nc3 -o $temp $input >/dev/null
check_kind_equals $temp "netCDF-4 classic model"


rm -f $temp
