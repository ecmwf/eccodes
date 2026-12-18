#!/bin/sh

# DESCRIPTION: ECC-880: grib_to_netcdf calculates the time wrongly for forecast data files from DWD
# REQUIRES: netcdf cdo

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-880
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp1=$TMPDIR/temp.test.1.${my_ID}
temp2=$TMPDIR/temp.test.2.${my_ID}
input=$my_data/dwd.grib2


${tools_dir}/grib_to_netcdf -o $temp1 $input >/dev/null
cdo info $temp1 >$temp2 2>/dev/null
grep -q "2019-01-30 04:00:00" $temp2


rm -f $temp1 $temp2
