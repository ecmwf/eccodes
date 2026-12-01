#!/bin/sh

# DESCRIPTION: ECC-962: grib_to_netcdf: Set date to 'hdate' for hindcast fields
# REQUIRES: netcdf cdo
# DISABLED: see https://jira.ecmwf.int/browse/SD-27528

# Always source the include script
. ./include


# Point to where the data is to be found and the reference files
my_ID=ECC-962
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}



tempNcd=$TMPDIR/temp.test.${my_ID}.nc
tempLog=$TMPDIR/temp.test.${my_ID}.log

input=$my_data/HC_tp2014_1st.msg01.grb
grib_check_key_equals $input "hdate,stream" "20140718 enfh"

${tools_dir}/grib_to_netcdf -o $tempNcd $input >/dev/null
# CDO reports the VALIDITY date which is hdate + 24hrs
cdo info $tempNcd > $tempLog 2>&1
grep -q '2014-07-19' $tempLog

# Clean up
rm -f $tempLog $tempNcd
