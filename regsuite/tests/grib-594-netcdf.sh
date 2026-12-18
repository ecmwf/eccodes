#!/bin/sh

# DESCRIPTION: GRIB-594 netcdf parameter names referring to the radiation
# REQUIRES: netcdf ncdump

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=594
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib
tempNC=$TMPDIR/temp.$my_ID.nc

have_ncdump=1
ncdump >/dev/null 2>&1 || { echo >&2 "No ncdump"; have_ncdump=1; }
# echo "have_ncdump=$have_ncdump"

#
# Create grib1 files with the right paramId
# and test the output NetCDF has correct standard name
#

# 176 = Surface net solar radiation
$tools_dir/grib_set -s paramId=176 $sample1 $temp
${tools_dir}/grib_to_netcdf -o ${tempNC} $temp > /dev/null
ncdump -h ${tempNC} | grep -q "ssr:standard_name.*surface_net_downward_shortwave_flux"

# 177 = Surface net thermal radiation
$tools_dir/grib_set -s paramId=177 $sample1 $temp
${tools_dir}/grib_to_netcdf -o ${tempNC} $temp > /dev/null
ncdump -h ${tempNC} | grep -q "str:standard_name.*surface_net_upward_longwave_flux"


rm -f ${tempNC} ${temp}
