#!/bin/sh

# DESCRIPTION: ECC-943: Add WMO definition to S2S ocean parameter Sea surface practical salinity 151219

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-943
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempS2S=$TMPDIR/temp.test.${my_ID}.s2s.tmpl
sample2=$samples_dir/GRIB2.tmpl

# 151219 is for S2S. See ECC-1342
${tools_dir}/grib_set -s productionStatusOfProcessedData=6 $sample2 $tempS2S

${tools_dir}/grib_set -s stepType=avg,paramId=151219 $tempS2S $temp
grib_check_key_equals $temp discipline,parameterCategory,parameterNumber,typeOfFirstFixedSurface '10 3 3 160'
grib_check_key_equals $temp name,shortName 'Sea surface practical salinity sos'

rm -f $temp $tempS2S
