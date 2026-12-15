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

label="grib_spectral_test"

tempFilt=temp.${label}.filt
tempGrib=temp.${label}.grib
tempText=temp.${label}.txt

input_complex=$ECCODES_SAMPLES_PATH/sh_ml_grib2.tmpl

$EXEC ${test_dir}/grib_spectral $input_complex $tempGrib

rm -f $tempGrib

# Now try spectral simple
tempSimple=temp.$label.simple.grib
${tools_dir}/grib_set  -rs packingType=spectral_simple $input_complex $tempSimple
$EXEC ${test_dir}/grib_spectral $tempSimple $tempGrib

# ECC-2126
${tools_dir}/grib_set -rs packingType=spectral_simple,J=9 $input_complex $tempGrib
grib_check_key_equals $tempGrib isMessageValid 0
${tools_dir}/grib_get -p isMessageValid $tempGrib 2>$tempText
grep -q "Inconsistent numbers" $tempText


# GRIB1: octet_number pack_long
input_complex=$ECCODES_SAMPLES_PATH/sh_ml_grib1.tmpl
${tools_dir}/grib_set  -s Nassigned=1 $input_complex $tempGrib

# GRIB1: J, K and M which match no known truncation. numberOfValues must fail (was -1)
${tools_dir}/grib_set -s J=20 $input_complex $tempGrib
set +e
${tools_dir}/grib_get -p numberOfValues $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Spectral Truncation Type Unknown" $tempText
# Data section too short for the truncation: the missing octets of the values are decoded as zeros
# (the truncation can be set before the values are), packedValues fails
${tools_dir}/grib_set -s J=127,K=127,M=127 $input_complex $tempGrib
${tools_dir}/grib_get -p avg $tempGrib > $tempText 2>&1
set +e
echo 'print "[packedValues]";' | ${tools_dir}/grib_filter - $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "data_sh_packed: Data section size mismatch" $tempText
# Range of values too large for the binary scale factor: should fail, not abort
set +e
${tools_dir}/grib_set -s scaleValuesBy=1e60 $input_complex $tempGrib 2>$tempText
status=$?
set -e
[ $status -ne 0 ]
grep -q -i -E "Cannot compute binary_scale_factor|scaled values (are )?out of range" $tempText
grep -q "Value out of coding range" $tempText

# Encode a spectral sample starting from GRIB2.tmpl
inputs="$ECCODES_SAMPLES_PATH/GRIB2.tmpl $ECCODES_SAMPLES_PATH/reduced_gg_pl_32_grib2.tmpl"
cat > $tempFilt <<EOF
    set numberOfDataPoints = 6;
    set numberOfValues = 6;
    set bitsPerValue = 16;
    set values = {33, 0, 1, 0, 2, 0};
    set typeOfFirstFixedSurface = 105;
    set scaleFactorOfFirstFixedSurface = 0;
    set scaledValueOfFirstFixedSurface = 0;

    set gridDefinitionTemplateNumber=50;
    set J=1;
    set K=1;
    set M=1;
    set spectralType = 1;
    set spectralMode = 1;

    # Need these two keys set to 0 so it works from reduced_gg too
    set numberOfOctectsForNumberOfPoints = 0;
    set interpretationOfNumberOfPoints = 0;

    set dataRepresentationTemplateNumber=51;
    write;
EOF
for s in $inputs; do
    ${tools_dir}/grib_filter -o $tempGrib $tempFilt $s
    if [ $HAVE_GEOGRAPHY -eq 1 ]; then
        ${tools_dir}/grib_get_data $tempGrib
    fi
    ${tools_dir}/grib_dump $tempGrib
    grib_check_key_equals $tempGrib packingType spectral_complex
    grib_check_key_equals $tempGrib gridType sh
done


# Minimal spectral
sample2=$ECCODES_SAMPLES_PATH/sh_ml_grib2.tmpl
cat > $tempFilt <<EOF
    set J=1;
    set K=1;
    set M=1;
    set JS=1;
    set KS=1;
    set MS=1;
    set values = {0, 1, 0, 2, 0, 9}; # Any old set of 6 values
    assert( numberOfDataPoints == 6 );
    assert( numberOfValues == 6 );
    write;
EOF
${tools_dir}/grib_filter -o $tempGrib $tempFilt $sample2
${tools_dir}/grib_ls -jn statistics $tempGrib
avg=$( ${tools_dir}/grib_get -p avg:i $tempGrib )
[ $avg -eq 0 ]

# Spectral simple with J=0 has two values (realPartOf00 and one coded value),
# so the scalar getter must fail instead of writing past its single element
cat > $tempFilt <<EOF
    set J=0;
    set K=0;
    set M=0;
    set values = {1.5, 2};
    assert( numberOfValues == 2 );
    write;
EOF
${tools_dir}/grib_filter -o $tempGrib $tempFilt $tempSimple
set +e
${tools_dir}/grib_get -p values $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Passed array is too small" $tempText

# Repacking when the packed values do not end on an octet boundary
# The samples have J=63 and JS=20 i.e., 462 unpacked (4 octets each) and 3698 packed values.
# With 18 bits per value the packed part needs 8320.5 octets
for sample in $ECCODES_SAMPLES_PATH/sh_ml_grib1.tmpl $ECCODES_SAMPLES_PATH/sh_ml_grib2.tmpl; do
    ${tools_dir}/grib_set -r -s bitsPerValue=18 $sample $tempGrib
    grib_check_key_equals $tempGrib bitsPerValue 18
    ${tools_dir}/grib_compare -c values -A 1e-3 $sample $tempGrib
done
# The bits of a partial last octet are not stored (and are decoded as zeros)
grib_check_key_equals $tempGrib section7Length 10173   # 5 + 462*4 + 8320


# Values too large for the 32-bit floats of the unpacked subset
set +e
${tools_dir}/grib_set -s scaleValuesBy=1e37 $sample2 $tempGrib >$tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q -E "value out of range for the unpacked subset|cannot be coded as an IEEE float" $tempText


# Invalid bitsPerValue (>64)
# --------------------------
${tools_dir}/grib_set -s bitsPerValue=65 $sample2 $tempGrib
set +e
${tools_dir}/grib_get -p avg $tempGrib 2>$tempText
status=$?
set -e
[ $status -ne 0 ]
grep -q -E "Invalid number of bits per value|bits per value [0-9]+ is out of range" $tempText
# The debug dump also decodes the packedValues key
${tools_dir}/grib_dump -D $tempGrib >/dev/null 2>&1


# Inconsistent truncation parameters (sub-set and pentagonal)
echo 'print "[unpackedValues]";' > $tempFilt
for s in $ECCODES_SAMPLES_PATH/sh_ml_grib1.tmpl $ECCODES_SAMPLES_PATH/sh_ml_grib2.tmpl; do
    for k in KS=19 K=62; do
        ${tools_dir}/grib_set -s $k $s $tempGrib
        set +e
        ${tools_dir}/grib_filter $tempFilt $tempGrib > $tempText 2>&1
        status=$?
        set -e
        [ $status -ne 0 ]
        grep -q "Decoding invalid" $tempText
        ${tools_dir}/grib_dump -D $tempGrib > $tempText 2>&1
    done
done


# Sub-set truncation JS larger than the truncation J (packedValues and unpackedValues)
${tools_dir}/grib_set -s JS=64,KS=64,MS=64 $ECCODES_SAMPLES_PATH/sh_ml_grib1.tmpl $tempGrib
for key in packedValues unpackedValues; do
    echo "print \"[$key]\";" > $tempFilt
    set +e
    ${tools_dir}/grib_filter $tempFilt $tempGrib > $tempText 2>&1
    set -e
    grep -q "Invalid truncation: sub_j=64, pen_j=63" $tempText
done


# Invalid sub-set truncation: JS, KS and MS not all equal, or greater than J, or a huge J
# Decoding packedValues/unpackedValues should fail rather than abort
for bad in "KS=1" "JS=64,KS=64,MS=64" "J=1500000000,K=1500000000,M=1500000000"; do
    ${tools_dir}/grib_set -s $bad $sample2 $tempGrib
    set +e
    ${tools_dir}/grib_get -n data $tempGrib > $tempText 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    grep -q "packedValues (Decoding invalid)" $tempText
    set +e
    ${tools_dir}/grib_get -p unpackedValues $tempGrib > $tempText 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    grep -q "unpackedValues (Decoding invalid)" $tempText
done


# GRIB1: Inconsistent sub-truncation (JS, KS, MS). Encoding the values should fail, not abort
tempBad=temp.$label.bad.grib
${tools_dir}/grib_set -s KS=19 $ECCODES_SAMPLES_PATH/sh_pl_grib1.tmpl $tempBad
set +e
echo 'set values = {1, 2, 3, 4};' | ${tools_dir}/grib_filter - $tempBad > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q -E "Invalid pentagonal resolution parameters|the sub-truncation [0-9]+ must be between 0 and the truncation" $tempText
rm -f $tempBad


# Inconsistent messages: values must not be decoded
echo 'print "[values]";' > $tempFilt

# The number of values is too small for the truncation J
${tools_dir}/grib_set -s numberOfValues=6 $sample2 $tempGrib
set +e
${tools_dir}/grib_filter $tempFilt $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Passed array is too small" $tempText

# The sub-set truncation JS is greater than the truncation J
for s in $ECCODES_SAMPLES_PATH/sh_ml_grib1.tmpl $ECCODES_SAMPLES_PATH/sh_ml_grib2.tmpl; do
    ${tools_dir}/grib_set -s J=1,K=1,M=1 $s $tempGrib
    set +e
    ${tools_dir}/grib_filter $tempFilt $tempGrib > $tempText 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    grep -q -E "Invalid pentagonal resolution parameters|the sub-truncation [0-9]+ must be between 0 and the truncation" $tempText
done


# Encoding with a sub-set truncation JS greater than the truncation J
${tools_dir}/grib_set -s J=1,K=1,M=1,JS=2,KS=2,MS=2,bitsPerValue=48 $ECCODES_SAMPLES_PATH/sh_ml_grib1.tmpl $tempGrib
echo 'set values={0,1,0,2,0,9}; write;' > $tempFilt
set +e
${tools_dir}/grib_filter -o $tempSimple $tempFilt $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q -E "Invalid subset truncation: JS=2 is greater than J=1|the sub-truncation 2 must be between 0 and the truncation 1" $tempText

# numberOfValues larger than (J+1)*(J+2): the dumpers must not abort
# ---------------------------------------------------------------------
${tools_dir}/grib_set -s numberOfValues=4170 $ECCODES_SAMPLES_PATH/sh_ml_grib2.tmpl $tempGrib
${tools_dir}/grib_dump -j $tempGrib > $tempText
${tools_dir}/grib_dump -O $tempGrib > $tempText

# Clean up
rm -f $tempSimple $tempFilt $tempGrib $tempText
