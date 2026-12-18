#!/bin/sh

# DESCRIPTION: ECC-672: Use WMO codes for new lightning parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-672
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

# Backward compatibility. Local codes should still be recognized
# --------------------------------------------------------------
${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=50 $sample2 $temp
grib_check_key_equals $temp 'paramId,shortName,name' '228050 litoti Instantaneous total lightning flash density'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=52 $sample2 $temp
grib_check_key_equals $temp 'paramId,shortName,name' '228052 licgi Instantaneous cloud-to-ground lightning flash density'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=51 $sample2 $temp
grib_check_key_equals $temp 'paramId,shortName,name' '228051 litota1 Averaged total lightning flash density in the last hour'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=57 $sample2 $temp
grib_check_key_equals $temp 'paramId,shortName,name' '228057 litota3 Averaged total lightning flash density in the last 3 hours'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=58 $sample2 $temp
grib_check_key_equals $temp 'paramId,shortName,name' '228058 litota6 Averaged total lightning flash density in the last 6 hours'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=53 $sample2 $temp
grib_check_key_equals $temp 'paramId,shortName,name' '228053 licga1 Averaged cloud-to-ground lightning flash density in the last hour'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=59 $sample2 $temp
grib_check_key_equals $temp 'paramId,shortName,name' '228059 licga3 Averaged cloud-to-ground lightning flash density in the last 3 hours'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=60 $sample2 $temp
grib_check_key_equals $temp 'paramId,shortName,name' '228060 licga6 Averaged cloud-to-ground lightning flash density in the last 6 hours'


# Newly created GRIB must use WMO codes
# ----------------------------------------
${tools_dir}/grib_set -s paramId=228050 $sample2 $temp
grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber,typeOfLevel" "0 17 4 entireAtmosphere"

${tools_dir}/grib_set -s paramId=228052 $sample2 $temp
grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber,typeOfLevel" "0 17 2 entireAtmosphere"

KEYS0='discipline,parameterCategory,parameterNumber,lengthOfTimeRange,typeOfStatisticalProcessing,typeOfLevel'
${tools_dir}/grib_set -s stepType=avg,paramId=228051 $sample2 $temp
grib_check_key_equals $temp $KEYS0 "0 17 4 1 0 entireAtmosphere"

${tools_dir}/grib_set -s stepType=avg,paramId=228057 $sample2 $temp
grib_check_key_equals $temp $KEYS0 "0 17 4 3 0 entireAtmosphere"

${tools_dir}/grib_set -s stepType=avg,paramId=228058 $sample2 $temp
grib_check_key_equals $temp $KEYS0 "0 17 4 6 0 entireAtmosphere"

${tools_dir}/grib_set -s stepType=avg,paramId=228053 $sample2 $temp
grib_check_key_equals $temp $KEYS0 "0 17 2 1 0 entireAtmosphere"

${tools_dir}/grib_set -s stepType=avg,paramId=228059 $sample2 $temp
grib_check_key_equals $temp $KEYS0 "0 17 2 3 0 entireAtmosphere"
${tools_dir}/grib_set -s stepType=avg,paramId=228060 $sample2 $temp
grib_check_key_equals $temp $KEYS0 "0 17 2 6 0 entireAtmosphere"


# Clean up
rm -f $temp
