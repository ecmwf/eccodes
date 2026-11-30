#!/bin/sh


# DESCRIPTION: GRIB-365 grib_dump assertion failure if seconds not zero

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-365
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

# Some errors are printed but they are unrelated to the 'seconds' field
# Just suppress them
${tools_dir}/grib_dump -O $my_data/testdata.grib >/dev/null 2>/dev/null

