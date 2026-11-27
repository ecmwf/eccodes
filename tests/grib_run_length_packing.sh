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

label="grib_run_length_packing_test"
tempGrib=temp.$label.grib
tempGribBad=temp.$label.bad.grib
tempOut=temp.$label.out.grib
tempFilt=temp.$label.filt
tempLog=temp.$label.log

# Decoding
# ------------------
input=$data_dir/run_length_packing.grib2
if [ ! -f "$input" ]; then
    echo " Input data file missing: $input"
    exit 0
fi

${tools_dir}/grib_dump $input

stats=$(${tools_dir}/grib_get -F%.5f -p packingType,min,max,avg $input)
[ "$stats" = "grid_run_length 1.00000 3.00000 1.00303" ]

grib_check_key_equals $input numberOfMissing 71493
grib_check_key_equals $input missingValuesPresent 1

# Invalid bitsPerValue
for bpv in 0 31 72 255; do
    ${tools_dir}/grib_set -s bitsPerValue=$bpv $input $tempGrib
    set +e
    ${tools_dir}/grib_get -p max $tempGrib > $tempLog 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    grep -q "Invalid number of bits per value" $tempLog
done

# Encoding
# -----------------
export ECCODES_DEBUG=-1
$EXEC ${test_dir}/grib_run_length_packing $tempGrib
unset ECCODES_DEBUG

${tools_dir}/grib_dump -O $tempGrib

if [ $HAVE_GEOGRAPHY -eq 1 ]; then
    ${tools_dir}/grib_get_data -mXXX $tempGrib
fi

grib_check_key_equals $tempGrib packingType grid_run_length

stats=`${tools_dir}/grib_get -M -F%.1f -p min,max,avg $tempGrib`
[ "$stats" = "10.1 10.3 10.2" ]

# Array passed in is too small
# -----------------------------
set +e
${tools_dir}/grib_get -p codedValues $tempGrib > $tempLog 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Passed array is too small" $tempLog

# More values encoded than numberOfValues
# ----------------------------------------
${tools_dir}/grib_set -s numberOfValues=3 $tempGrib $tempGribBad
set +e
${tools_dir}/grib_get -p avg $tempGribBad > $tempLog 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "numberOfValues mismatch: j=3, n=1, number_of_values=3" $tempLog

# Encoding with bitsPerValue > 16
# -------------------------------
cat > $tempFilt <<EOF
  set bitsPerValue = 24;
  set values = { 10.1, 10.2, 10.3, 10.1 };
  write;
EOF
${tools_dir}/grib_filter -o $tempOut $tempFilt $tempGrib
grib_check_key_equals $tempOut bitsPerValue,section7Length "24 17"
stats=`${tools_dir}/grib_get -M -F%.1f -p min,max,avg $tempOut`
[ "$stats" = "10.1 10.3 10.2" ]

# Invalid bitsPerValue (>30)
# --------------------------
set +e
${tools_dir}/grib_set -r -s bitsPerValue=31 $tempGrib $tempOut 2> $tempLog
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid number of bits per value" $tempLog

${tools_dir}/grib_set -s bitsPerValue=31 $tempGrib $tempOut
set +e
${tools_dir}/grib_get -p max $tempOut 2> $tempLog
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid number of bits per value" $tempLog


# Section 7 length below the size of its header
# ----------------------------------------------
offset=`${tools_dir}/grib_get -p offsetSection7 $input`
cp $input $tempGribBad
printf '\000\000\000\004' | dd of=$tempGribBad bs=1 seek=$offset conv=notrunc 2>/dev/null
set +e
${tools_dir}/grib_get -M -p max $tempGribBad > $tempLog 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid section length 4" $tempLog

# Clean up
rm -f $tempGrib $tempGribBad $tempOut $tempFilt $tempLog
