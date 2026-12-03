#!/bin/sh

# DESCRIPTION: GRIB-951: Assertion: set packingType grid_second_order (boustrophedonic) on constant field

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=951
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# These are constant fields so 2nd order packing does not apply to them
# The new gribs should be the same as original

# GRIB1: Have to ignore the dataFlag change. Not sure why this gets set!
# Re binaryScaleFactor: See ECC-2012
input=$sample1
${tools_dir}/grib_set -r -s packingType=grid_second_order_boustrophedonic    $input $temp
${tools_dir}/grib_compare -b dataFlag,binaryScaleFactor $input $temp

${tools_dir}/grib_set -r -s packingType=grid_second_order_no_boustrophedonic $input $temp
${tools_dir}/grib_compare -b dataFlag,binaryScaleFactor $input $temp

# GRIB2
input=$sample2
${tools_dir}/grib_set -r -s packingType=grid_second_order_boustrophedonic    $input $temp
${tools_dir}/grib_compare -b binaryScaleFactor $input $temp
${tools_dir}/grib_set -r -s packingType=grid_second_order_no_boustrophedonic $input $temp
${tools_dir}/grib_compare -b binaryScaleFactor $input $temp


rm -f $temp
