#!/bin/sh

# DESCRIPTION: GRIB-871: Soil layers for UERRA

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-871
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# level is the same as bottomLevel
# This GRIB has typeOfFirstFixedSurface = 151 and typeOfSecondFixedSurface = 151
input=$my_data/fc.sot.sl.3.sfx.tiny.grib2
grib_check_key_equals $input level,topLevel,bottomLevel,mars.levelist,mars.levtype "3 2 3 3 sol"

rm -f $temp
