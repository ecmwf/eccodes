#!/bin/sh

# DESCRIPTION: ECC-1818: GRIB Geoiterator issues for Lambert azimuthal equal area

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1818
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}.txt

# Badly encoded
input=$my_data/weird_laea.grib2
set +e
${tools_dir}/grib_get_data $input > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid value" $temp
grep -q "Error instantiating iterator lambert_azimuthal_equal_area" $temp


# Std. parallel is the North Pole
input=$my_data/out-likely-good.grib2
${tools_dir}/grib_get_data $input > /dev/null


# Clean up
rm -f $temp
