#!/bin/sh

# DESCRIPTION: GRIB-699 grib_to_netcdf with S2S data
# REQUIRES: netcdf ncdump

# Always source the include script
. ./include


# Point to where the data is to be found and the reference files
my_ID=699
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.nc

input=$my_data/slhf.hc.grib2
grib_check_key_equals $input "class,isHindcast,hdate,dataDate" "s2 1 20100925 20100925"

${tools_dir}/grib_to_netcdf -o $temp $input >/dev/null
ncdump $temp | grep -q "time = 971424 ;"

# Clean up
rm -f $temp
