#!/bin/sh

# DESCRIPTION: ECC-466: parameters for evaporation in the last 6 and 24 hrs
# DISABLED: disabled in the original regression suite

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-466
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

# Check existing EFAS gribs
# --------------------------
input=$my_data/efas_eva06.grib2
grib_check_key_equals $input lengthOfTimeRange,paramId,shortName "6 260265 eva06"

input=$my_data/efas_eva24.grib2
grib_check_key_equals $input lengthOfTimeRange,paramId,shortName "24 260266 eva24"

# Change lengthOfTimeRange
# --------------------------
${tools_dir}/grib_set -s lengthOfTimeRange=4 $input $temp
grib_check_key_equals $temp lengthOfTimeRange,paramId,shortName "4 260259 eva"


# Create new GRIB
# ---------------
${tools_dir}/grib_set -s stepType=accum,paramId=260265 $sample2 $temp
grib_check_key_equals $temp name "Evaporation in the last 6 hours"
${tools_dir}/grib_set -s stepType=accum,paramId=260266 $sample2 $temp
grib_check_key_equals $temp name "Evaporation in the last 24 hours"

#-----------------
rm -f $temp
