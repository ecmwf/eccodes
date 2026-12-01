#!/bin/sh

# DESCRIPTION: ECC-861: GRIB2: The 'time' namespace not defined for product definition templates 55 and 59

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-861
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

${tools_dir}/grib_set -s productDefinitionTemplateNumber=55 $sample2 $temp
${tools_dir}/grib_ls -n time $temp >/dev/null

${tools_dir}/grib_set -s productDefinitionTemplateNumber=59 $sample2 $temp
${tools_dir}/grib_ls -n time $temp >/dev/null

rm -f $temp
