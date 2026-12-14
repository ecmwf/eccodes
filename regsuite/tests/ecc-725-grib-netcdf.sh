#!/bin/sh

# DESCRIPTION: ECC-725: grib_to_netcdf: Does not preserve MARS type
# REQUIRES: netcdf ncdump

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-725
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempNetcdf=$TMPDIR/temp.test.${my_ID}.nc

input=$my_data/tests_types.grib1
# Keep mars type as a dimension so remove it from the default ignore list.
# The default ignore list is:
#   method, type, stream, refdate, hdate
${tools_dir}/grib_to_netcdf -I stream -o $tempNetcdf $input >/dev/null 2>&1
# Output should have 3 types: em, es and pf
# We encode their codes in the NetCDF
ncdump -h $tempNetcdf >/dev/null
ncdump $tempNetcdf | grep -q 'type = 17, 18, 11 ;'

rm -f $tempNetcdf
