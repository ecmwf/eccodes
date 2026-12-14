#!/bin/sh

# DESCRIPTION: ECC-1162: GRIB2: Remove typeOfFirstFixedSurface from cnmc paramId 500044

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1162
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

${tools_dir}/grib_set -s centre=cnmc,discipline=0,parameterCategory=1,parameterNumber=60 \
    $sample2 $temp
# It must not match 500044
grib_check_key_equals $temp paramId,shortName "228141 sd"


rm -f $temp
