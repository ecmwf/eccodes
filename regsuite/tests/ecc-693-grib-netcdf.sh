#!/bin/sh

# DESCRIPTION: ECC-693: grib_to_netcdf: fails with UKMO GRIB (fields are not considered distinct)
# REQUIRES: netcdf ncdump

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-693
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


temp=$TMPDIR/temp.test.${my_ID}
input=$my_data/egrr.grib2
${tools_dir}/grib_to_netcdf -o $temp $input > /dev/null
ncdump -h $temp                             > /dev/null

rm -f $temp
