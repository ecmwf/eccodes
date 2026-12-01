#!/bin/sh

# DESCRIPTION: GRIB-862 GRIB1 Local definition 19: misleading key names

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=862
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.$this_test.grib1
sample1=$samples_dir/GRIB1.tmpl

${tools_dir}/grib_set -s setLocalDefinition=1,localDefinitionNumber=19 $sample1               $temp

${tools_dir}/grib_get -p powerOfTenUsedToScaleClimateWeight,weightAppliedToClimateMonth1      $temp>/dev/null
${tools_dir}/grib_get -p firstMonthUsedToBuildClimateMonth1,lastMonthUsedToBuildClimateMonth1 $temp>/dev/null
${tools_dir}/grib_get -p firstMonthUsedToBuildClimateMonth2,lastMonthUsedToBuildClimateMonth2 $temp>/dev/null

rm -f $temp
