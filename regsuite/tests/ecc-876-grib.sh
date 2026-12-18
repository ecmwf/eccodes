#!/bin/sh

# DESCRIPTION: ECC-876: Add 200-metre U and V wind components and modify 10 and 100-metre related parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-876
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# ---------------------------------------------------
# EXISTING PARAMETERS
# ---------------------------------------------------
${tools_dir}/grib_set -s paramId=228246 $sample2 $temp
grib_check_key_equals $temp discipline,parameterCategory,shortName '0 2 100u'

${tools_dir}/grib_set -s paramId=228247 $sample2 $temp
grib_check_key_equals $temp discipline,parameterCategory,shortName '0 2 100v'

${tools_dir}/grib_set -s paramId=228249 $sample2 $temp
grib_check_key_equals $temp discipline,parameterCategory,shortName '0 2 100si'


# Now create a legacy GRIB with discipline 192
# The paramId should be reconstructed
${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=246 $sample2 $temp
grib_check_key_equals $temp paramId,name '228246 100 metre U wind component'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=247 $sample2 $temp
grib_check_key_equals $temp paramId,name '228247 100 metre V wind component'

${tools_dir}/grib_set -s discipline=192,parameterCategory=228,parameterNumber=249 $sample2 $temp
grib_check_key_equals $temp paramId,name '228249 100 metre wind speed'

# --------------
# NEW PARAMETERS
# --------------
for sam in $sample1 $sample2; do
    ${tools_dir}/grib_set -s paramId=228239 $sam $temp
    grib_check_key_equals $temp paramId,name '228239 200 metre U wind component'

    ${tools_dir}/grib_set -s paramId=228240 $sam $temp
    grib_check_key_equals $temp paramId,name '228240 200 metre V wind component'

    ${tools_dir}/grib_set -s paramId=228241 $sam $temp
    grib_check_key_equals $temp paramId,name '228241 200 metre wind speed'
done


# Clean up
rm -f $temp
