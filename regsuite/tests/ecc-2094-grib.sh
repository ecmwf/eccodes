#!/bin/sh

# DESCRIPTION: ECC-2094: GRIB: Longitudes are out of range in reduced_gg subarea file

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-2094
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/latlon_problem.grib
${tools_dir}/grib_get_data $input > $temp

#tail -n1 $temp
tail -n1 $temp | grep -q "^   34.060   45.000 "


# Clean up
rm -f $temp
