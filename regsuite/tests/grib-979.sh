#!/bin/sh

# DESCRIPTION: GRIB-979: UERRA conversion to GRIB2 issue (sfc become hl level)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-979
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

input=$my_data/albedo.uerra.grib2

# Existing file level < 10 therefore SFC
grib_check_key_equals $input "productionStatusOfProcessedData,typeOfFirstFixedSurface:i,mars.levtype,level" "9 103 sfc 0"

# Change level and check for HL
${tools_dir}/grib_set -s level=11 $input $temp
grib_check_key_equals $temp  "mars.levtype,level" "hl 11"


rm -f $temp
