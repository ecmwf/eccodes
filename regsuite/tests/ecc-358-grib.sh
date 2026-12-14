#!/bin/sh

# DESCRIPTION: ECC-358: Update GRIB2 definitions with the latest WMO V18.0.0 code tables/templates

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-358
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

KEYS="tablesVersion=18,inputProcessIdentifier=66,inputOriginatingCentre=98,typeOfPostProcessing=7"

for pdtn in 70 71 72 73; do
  ${tools_dir}/grib_set -s productDefinitionTemplateNumber=$pdtn,$KEYS $sample2 $temp
  grib_check_key_equals $temp "inputProcessIdentifier,typeOfPostProcessing" "66 7"
  ${tools_dir}/grib_dump -O $temp | grep -q 'productDefinitionTemplateNumber.*Post-processing'
  rm -f $temp
done

rm -f $temp
