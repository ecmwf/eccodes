#!/bin/sh

# DESCRIPTION: ECC-547: Add WMO definition to 2 wave parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-547
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

# Backward compatibility. Local codes should still be recognized
# --------------------------------------------------------------
${tools_dir}/grib_set -s discipline=192,parameterCategory=140,parameterNumber=221 $sample2 $temp
grib_check_key_equals $temp paramId 140221

${tools_dir}/grib_set -s discipline=192,parameterCategory=140,parameterNumber=231 $sample2 $temp
grib_check_key_equals $temp paramId 140231


# Newly created GRIB must use WMO codes
# ----------------------------------------
${tools_dir}/grib_set -s paramId=140221 $sample2 $temp
grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber" "10 0 28"

${tools_dir}/grib_set -s paramId=140231 $sample2 $temp
grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber" "10 0 34"


# Decode with other centre
# -------------------------
${tools_dir}/grib_set -s centre=0,discipline=10,parameterCategory=0,parameterNumber=28 $sample2 $temp
grib_check_key_equals $temp paramId 140221

${tools_dir}/grib_set -s centre=0,discipline=10,parameterCategory=0,parameterNumber=34 $sample2 $temp
grib_check_key_equals $temp paramId 140231


# Newly created GRIB with another centre must use WMO codes
# ---------------------------------------------------------
${tools_dir}/grib_set -s centre=0,paramId=140221 $sample2 $temp
grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber" "10 0 28"

${tools_dir}/grib_set -s centre=0,paramId=140231 $sample2 $temp
grib_check_key_equals $temp "discipline,parameterCategory,parameterNumber" "10 0 34"

rm -f $temp
