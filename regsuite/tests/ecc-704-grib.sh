#!/bin/sh

# DESCRIPTION: ECC-704: Wrong latitude values returned for sub-area

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-704
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
input=$my_data/t137_subarea.grib

${tools_dir}/grib_get_data $input > $temp
diff $my_ref/t137_subarea.ggd.ref $temp >/dev/null 2>&1

rm -f $temp
