#!/bin/sh


# DESCRIPTION: GRIB-394 grib_filter arithmetic operators not correct for floating point values

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-394
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
myfilt1=${my_data}/check1.filter
myfilt2=${my_data}/check2.filter

${tools_dir}/grib_filter $myfilt1 $samples_dir/gg_sfc_grib1.tmpl >/dev/null

# Extra tests. This mixes double, long and string comparisons all
# in one IF statement
${tools_dir}/grib_filter $myfilt2 $samples_dir/GRIB1.tmpl > /dev/null
