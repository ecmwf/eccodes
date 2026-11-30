#!/bin/sh

# DESCRIPTION: ECC-1370: Add the 1.5m versions of 2t, 2d, mn2t6 and mx2t6 for S2S

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1370
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

input=$my_data/uerra_eswi.grib2

${tools_dir}/grib_get -n parameter $input > $temp
ref=$my_ref/uerra_eswi.grib_ls.txt
diff $ref $temp


rm -f $temp
