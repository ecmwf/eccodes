#!/bin/sh

# DESCRIPTION: ExtraLocalSection: GRIB2 local section with extra keys

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ExtraLocalSection
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

# Add it to the sample
${tools_dir}/grib_set -s setLocalDefinition=1,addExtraLocalSection=1 $sample2 $temp
grib_check_key_equals $temp extraLocalSectionNumber 300
grib_check_key_equals $temp dimensionType layer
grib_check_key_equals $temp dimensionNumber 0

# Check input
input=$my_data/lai_hv.tiny.grib2
grib_check_key_equals $input 'extraLocalSectionPresent' 1
grib_check_key_equals $input 'section2Length'           24
grib_check_key_equals $input 'extraLocalSectionNumber'  300

# Remove it
${tools_dir}/grib_set -s deleteExtraLocalSection=1 $input $temp
grib_check_key_equals $temp 'extraLocalSectionPresent,addExtraLocalSection' '0 0'
grib_check_key_equals $temp section2Length  17

rm -f $temp
