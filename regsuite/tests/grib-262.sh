#!/bin/sh

# DESCRIPTION: GRIB-262 Conversion from GRIB2 to GRIB1 works without error for L137 data

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-262
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
grib2=${my_data}/T1279L137.grib
temp=$TMPDIR/$this_test-temp.grib1

# Do not bomb out if commands fail
set +e

# Try some invalid values for a key i.e. value too large for octets
# Note: Ni in grib1 is 2 octets
$tools_dir/grib_set -s Ni=65536 $sample1 $temp 2>/dev/null
if [ $? -eq 0 ]; then
   echo "Setting illegal value should have failed!"
   exit 1
fi

# Note: parameterCategory in grib2 is 1 octet
$tools_dir/grib_set -s parameterCategory=666 $sample2 $temp 2>/dev/null
if [ $? -eq 0 ]; then
   echo "Setting illegal value should have failed!"
   exit 1
fi

# Conversion to grib1 should fail since NumVerticalCoords too large for grib1
rm -f $temp
$tools_dir/grib_set -s edition=1 $grib2 $temp 2>/dev/null
if [ $? -eq 0 ]; then
   echo "Conversion to edition 1 should have failed!"
   exit 1
fi

rm -f $temp
