#!/bin/sh

# DESCRIPTION: ECC-522: Lat/Lon iterator gives wrong result for some scanning modes

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-522
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# The original file is GRIB1. To compare it with wgrib2 (CSV export) and how it plots,
# we have to convert to GRIB2 and select 1st message
input=$my_data/wind.msg01.grib2
${tools_dir}/grib_get_data -F%g $input > $temp
ref_file=`basename $input`.ref
diff $my_ref/$ref_file $temp >/dev/null


rm -f $temp
