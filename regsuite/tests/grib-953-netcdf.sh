#!/bin/sh

# DESCRIPTION: GRIB-953 grib_to_netcdf and missingValue
# REQUIRES: netcdf cdo

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=953
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.$this_test.grib
tempNcdf=$TMPDIR/temp.$this_test.nc
sample1=$samples_dir/GRIB1.tmpl
filter=$my_data/write.filter


input=$sample1
${tools_dir}/grib_filter -o $tempGrib $filter $input
grib_check_key_equals $tempGrib "numberOfDataPoints,numberOfMissing" "6 1"

${tools_dir}/grib_to_netcdf -o $tempNcdf $tempGrib >/dev/null

# Use CDO to print NetCDF values. The missing value will be -32767 (SHORT)
# Only the second value should be a missing value
values=`cdo output $tempNcdf 2>/dev/null`
values=`echo $values | sed -e 's/  */ /g'`
[ "$values" = "9994.57 -32767 9995 9999 9996.7 9997.9" ]

#ncdump $tempNcdf | grep -q "32767, -1234, 16506 ;"

# Clean up
rm -f $tempGrib
rm -f $tempNcdf
