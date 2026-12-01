#!/bin/sh

# DESCRIPTION: GRIB-370 grib_dump padding_grid0_1 = *** ERR=-6 (Passed array is too small)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=370
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

# Don't fail on errors.  The files we compare ARE different so expect grib_compare to
# exit with non-zero exit code
set +e

input=$my_data/tn.grib1

${tools_dir}/grib_dump -O $input | grep -q 'Passed array is too small'
if [ $? -eq 0 ]; then
   # Oops.  Grep found the offending text in the output
   echo "grib_dump produced error!"
   exit 1
fi
