#!/bin/sh

# DESCRIPTION: GRIB-406 grib_get_data: Values outside of subarea specified

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-406
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$this_test.data
gribfile=${my_data}/out.grib
reffile=${my_ref}/out.grib.data

${tools_dir}/grib_get_data $gribfile > $temp
diff $temp $reffile >/dev/null

rm -f $temp
