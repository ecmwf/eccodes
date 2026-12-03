#!/bin/sh

# DESCRIPTION: ECC-947: MARS: add new streams WFAS and WFCL (GLOFAS) matching the existing EFAS and EFCL (EFAS)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-947
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/gg_sfc_grib2.tmpl

# Input sample should have a MARS local use section
${tools_dir}/grib_set -s stream=wfcl $sample2 $temp
grib_check_key_equals $temp marsStream 'wfcl'

${tools_dir}/grib_set -s type=sfo $sample2 $temp
${tools_dir}/grib_dump -O $temp | grep -q 'marsType.*Simulations with forcing'

rm -f $temp
