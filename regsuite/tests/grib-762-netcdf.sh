#!/bin/sh

# DESCRIPTION: GRIB-762: CRASH: grib_to_netcdf on S2S data (forecast)
# REQUIRES: netcdf ncdump

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=762
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.nc



input=$my_data/lfpw_sshf_0.msg01.grib
grib_check_key_equals $input "class,isHindcast,dataDate" "s2 0 20150401"

${tools_dir}/grib_to_netcdf -o $temp $input >/dev/null
ncdump $temp | grep -q "time = 1010256 ;"

# Clean up
rm -f $temp
