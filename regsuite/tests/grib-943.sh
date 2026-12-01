#!/bin/sh

# DESCRIPTION: GRIB-943: GRIB2 uses the same originating centre table as GRIB1

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=943
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.${my_ID}.grib2

${tools_dir}/grib_set -s centre=289 $sample2 $temp
${tools_dir}/grib_dump -O $temp | grep -q 'centre = 289.*Zambia'

###############################
rm -f $temp
