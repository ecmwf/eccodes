#!/bin/sh

# DESCRIPTION: ECC-1081: 'level' is not edition-independent for potential vorticity

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1081
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.test.${my_ID}.grib
tempGrib1=$TMPDIR/temp.test.${my_ID}.grib1
tempGrib2=$TMPDIR/temp.test.${my_ID}.grib2
tempLog1=$TMPDIR/temp.test.${my_ID}.log1
tempLog2=$TMPDIR/temp.test.${my_ID}.log2


# ------------------------
# Test reading the level
# ------------------------
input=$my_data/test_q_pv_ed1.grib1

${tools_dir}/grib_set -s edition=2 $input $tempGrib
${tools_dir}/grib_get -p level $input    > $tempLog1
${tools_dir}/grib_get -p level $tempGrib > $tempLog2
diff $tempLog1 $tempLog2

BLACKLIST="-b latitudeOfFirstGridPointInDegrees,latitudeOfLastGridPointInDegrees,param"
${tools_dir}/grib_compare -e $BLACKLIST $input $tempGrib

# ------------------------
# Test setting the level
# ------------------------
${tools_dir}/grib_copy -w count=2 $input $tempGrib1
${tools_dir}/grib_set -s edition=2 $tempGrib1 $tempGrib2
grib_check_key_equals $tempGrib2 level 1500

${tools_dir}/grib_set -s level=1500 $tempGrib2 $tempGrib
grib_check_key_equals $tempGrib level 1500
${tools_dir}/grib_compare $tempGrib2 $tempGrib

# ------------------------
# Test setting the level
# ------------------------
input=$samples_dir/GRIB2.tmpl
${tools_dir}/grib_set -s typeOfFirstFixedSurface=109,level=1500 $input $tempGrib
grib_check_key_equals $tempGrib level 1500
sf=$(${tools_dir}/grib_get -p scaleFactorOfFirstFixedSurface $tempGrib)
sv=$(${tools_dir}/grib_get -p scaledValueOfFirstFixedSurface $tempGrib)
levelCalculated=$(awk -v sv="$sv" -v sf="$sf" 'BEGIN { printf "%.0f", (sv / 10^sf) * 10^9 }')
if [ $levelCalculated -ne 1500 ] ; then
 echo "FAILED scaleFactorOfFirstFixedSurface and/or scaledValueOfFirstFixedSurface are not ok"
 exit 1
fi

# Clean up
rm -f $tempLog1 $tempLog2 $tempGrib $tempGrib1 $tempGrib2
