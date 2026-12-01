#!/bin/sh

# DESCRIPTION: ECC-467: JRA55: map indicatorOfTypeOfLevel=101 to mars.levtype='sfc'

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-467
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.test.${my_ID}

# Check proper JRA55 file
input=$my_data/jra55.hcc.grib1
grib_check_key_equals $input indicatorOfTypeOfLevel:i,mars.levtype "101 sfc"

# Change subCentre
${tools_dir}/grib_set -s subCentre=0 $input $temp
grib_check_key_equals $temp indicatorOfTypeOfLevel:i,mars.levtype "101 101"

rm -f $temp
