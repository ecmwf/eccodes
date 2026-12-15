#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

. ./include.ctest.sh

label="grib_complex_test"
temp=${label}".grib.tmp"
temp1=${label}".1.tmp"
temp2=${label}".2.tmp"
tempFilt=${label}".filt.tmp"
tempLog=${label}".log"

files="sample.grib2"

for file in $files; do
  infile=${data_dir}/$file
  ${tools_dir}/grib_set -r -s packingType=grid_complex $infile $temp

  grib_check_key_equals $temp packingType grid_complex

  ${tools_dir}/grib_get '-F%.2f' -p min,max,avg $infile > $temp1
  ${tools_dir}/grib_get '-F%.2f' -p min,max,avg $temp   > $temp2
  diff $temp1 $temp2

  rm -f $temp $temp1 $temp2
done

# ECC-536
infile=${data_dir}/gfs.complex.mvmu.grib2
if [ $HAVE_AEC -eq 1 ]; then
  for pt in grid_simple grid_ccsds; do
    ${tools_dir}/grib_set -r -s packingType=$pt $infile $temp
    stats1=`${tools_dir}/grib_get -M -F%.1f -n statistics $infile`
    stats2=`${tools_dir}/grib_get -M -F%.1f -n statistics $temp`
    [ "$stats1" = "$stats2" ]
    grib_check_key_equals $temp bitmapPresent,packingType "1 $pt"
    rm -f $temp
  done
fi

infile=${data_dir}/gfs.c255.grib2
grib_check_key_equals $infile 'missingValueManagementUsed,bitmapPresent' '0 1'
grib_check_key_equals $infile 'numberOfMissing,numberOfMissingValues' '7665 7665'

# Packed data which does not fit in the Data Section
# --------------------------------------------------
infile=${data_dir}/sample.grib2
${tools_dir}/grib_set -r -s packingType=grid_complex $infile $temp
# Group descriptors (references, widths and lengths) beyond the end of the section
${tools_dir}/grib_set -s numberOfGroupsOfDataValues=100000 $temp $temp1
set +e
${tools_dir}/grib_get -p max $temp1 > $temp2 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Data section size mismatch" $temp2

# Group values beyond the end of the section
${tools_dir}/grib_set -s referenceForGroupWidths=30 $temp $temp1
set +e
${tools_dir}/grib_get -p max $temp1 > $temp2 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Data section size mismatch" $temp2
# Nearest point whose index is equal to the number of coded values
# Make a 2x2 field with one missing point (3 coded values) and then drop its bitmap,
# so the last grid point (index 3) has no coded value
if [ $HAVE_GEOGRAPHY -eq 1 ]; then
  cat > $tempFilt <<EOF
    set Ni = 2; set Nj = 2;
    set latitudeOfFirstGridPointInDegrees = 10; set longitudeOfFirstGridPointInDegrees = 0;
    set latitudeOfLastGridPointInDegrees  = 0;  set longitudeOfLastGridPointInDegrees  = 10;
    set iDirectionIncrementInDegrees = 10; set jDirectionIncrementInDegrees = 10;
    set bitmapPresent = 1;
    set values = { 9999, 1, 2, 3 };
    set packingType = "grid_complex";
    write;
EOF
  ${tools_dir}/grib_filter -o $temp $tempFilt $ECCODES_SAMPLES_PATH/GRIB2.tmpl
  grib_check_key_equals $temp packingType,numberOfDataPoints,numberOfValues 'grid_complex 4 3'
  result=`${tools_dir}/grib_get -F%.0f -l 0,10,1 $temp | tr -d ' '`
  [ "$result" = "3" ]

  ${tools_dir}/grib_set -s bitMapIndicator=255 $temp $temp1
  grib_check_key_equals $temp1 numberOfDataPoints,numberOfValues,bitmapPresent '4 3 0'
  set +e
  ${tools_dir}/grib_get -l 0,10,1 $temp1 > $temp2 2>&1
  status=$?
  set -e
  [ $status -ne 0 ]
  grep -q "Invalid argument" $temp2
fi

# Encoding of infinite values should fail
infile=${data_dir}/sample.grib2
${tools_dir}/grib_set -r -s packingType=grid_ieee $infile $temp1
${tools_dir}/grib_set -s scaleValuesBy=1e200 $temp1 $temp2
${tools_dir}/grib_set -s scaleValuesBy=1e200 $temp2 $temp1
for pt in grid_complex grid_complex_spatial_differencing; do
  set +e
  ${tools_dir}/grib_set -r -s packingType=$pt $temp1 $temp > $tempLog 2>&1
  status=$?
  set -e
  [ $status -ne 0 ]
  grep -q "value out of range" $tempLog
done

# Invalid bit widths in the Data Representation Section
# ------------------------------------------------------
infile=${data_dir}/sample.grib2
${tools_dir}/grib_set -r -s packingType=grid_complex $infile $temp
for key in bitsPerValue numberOfBitsUsedForTheGroupWidths numberOfBitsUsedForTheScaledGroupLengths referenceForGroupWidths; do
  ${tools_dir}/grib_set -s $key=65 $temp $temp1
  set +e
  ${tools_dir}/grib_get -p max $temp1 2>$temp2
  status=$?
  set -e
  [ $status -ne 0 ]
  grep -q "Invalid" $temp2
done

${tools_dir}/grib_set -r -s packingType=grid_complex_spatial_differencing $infile $temp
${tools_dir}/grib_set -s numberOfOctetsExtraDescriptors=9 $temp $temp1
set +e
${tools_dir}/grib_get -p max $temp1 2>$temp2
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid numberOfOctetsExtraDescriptors" $temp2

# Group lengths larger than the number of values
${tools_dir}/grib_set -r -s packingType=grid_complex $infile $temp
for kv in referenceForGroupLengths=2000000000 lengthIncrementForTheGroupLengths=255; do
  ${tools_dir}/grib_set -s $kv $temp $temp1
  set +e
  ${tools_dir}/grib_get -p max $temp1 2>$temp2
  status=$?
  set -e
  [ $status -ne 0 ]
  grep -q "Invalid length .* of group" $temp2
done

# Clean up
rm -f $temp $temp1 $temp2 $tempLog $tempFilt
