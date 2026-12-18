#!/bin/sh

# DESCRIPTION: ECC-1713: Add correct definition to discipline 192 parameter 228004; mean2t for DestinE ClimateDT

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1713
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

# Production status of data
#   6 = S2S operational products
#  10 = Copernicus regional reanalysis (CARRA/CERRA)

${tools_dir}/grib_set -s \
  paramId=167,productionStatusOfProcessedData=10,productDefinitionTemplateNumber=8,typeOfStatisticalProcessing=0 \
  $sample2 $temp
grib_check_key_equals $temp paramId,shortName,cfVarName '167 2t t2m'


${tools_dir}/grib_set -s \
  paramId=167,productionStatusOfProcessedData=6,productDefinitionTemplateNumber=8,typeOfStatisticalProcessing=0 \
  $sample2 $temp
grib_check_key_equals $temp paramId,shortName,cfVarName '167 2t t2m'

# Clean up
rm -f $temp
