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

# In a message with complex packing, bitsPerValue is the width of the group references and not the precision
# of the values. Setting values must not take it for the precision

label="grib_complex_packing_precision_test"
tempSimple=temp.$label.simple.grib
tempComplex=temp.$label.complex.grib
tempConst=temp.$label.const.grib
tempFine=temp.$label.fine.grib
temp1=temp.$label.1.grib
temp2=temp.$label.2.grib
tempFilt=temp.$label.filt
tempFineFilt=temp.$label.fine.filt
tempTenthsFilt=temp.$label.tenths.filt
tempLog=temp.$label.log

# Values which need steps of 0.125
awk 'BEGIN {
    printf "set values = {";
    for (i = 0; i < 496; i++) printf "%s%.3f", (i ? "," : ""), 2000000 + (i % 4 == 1 ? 0.125 : i % 4 - (i % 4 > 1));
    print "}; write;";
}' > $tempFineFilt
${tools_dir}/grib_filter -o $tempFine $tempFineFilt $ECCODES_SAMPLES_PATH/GRIB2.tmpl

# Values with a precision of 0.1 and missing values without a bitmap. 999.9 times 10 is the same as missingValue
awk 'BEGIN {
    printf "set missingValue = 9999; set values = {";
    for (i = 0; i < 496; i++) printf "%s%.1f", (i ? "," : ""), (i % 4 == 3 ? 9999 : 999.7 + 0.2 * (i % 4));
    print "}; write;";
}' > $tempTenthsFilt
for packing in grid_complex grid_complex_spatial_differencing; do
    ${tools_dir}/grib_set -s packingType=$packing $ECCODES_SAMPLES_PATH/GRIB2.tmpl $temp1
    ${tools_dir}/grib_filter -o $tempComplex $tempTenthsFilt $temp1
    grib_check_key_equals $tempComplex bitmapPresent,numberOfMissing "0 124"

    ${tools_dir}/grib_set -s changeDecimalPrecision=1 $tempComplex $temp1
    grib_check_key_equals $temp1 decimalScaleFactor,binaryScaleFactor,numberOfMissing "1 0 124"
    ${tools_dir}/grib_compare -A 0.001 -c data:n $tempComplex $temp1

    ${tools_dir}/grib_copy -r $temp1 $temp2
    cmp $temp1 $temp2
done

# The largest packed value has to stay below 2^23, also after rounding: the group references of second order
# spatial differencing cannot hold more (ECC-1968). 1677721.5 times 10 is 2^24 - 1
awk 'BEGIN {
    printf "set values = {";
    for (i = 0; i < 496; i++) printf "%s%.1f", (i ? "," : ""), (i % 2 ? 1677721.5 : 0);
    print "}; write;";
}' > $tempFilt
${tools_dir}/grib_set -s packingType=grid_complex_spatial_differencing,orderOfSpatialDifferencing=2 $ECCODES_SAMPLES_PATH/GRIB2.tmpl $temp1
${tools_dir}/grib_filter -o $tempComplex $tempFilt $temp1
grib_check_key_equals $tempComplex orderOfSpatialDifferencing 2
${tools_dir}/grib_set -s changeDecimalPrecision=1 $tempComplex $temp1
${tools_dir}/grib_compare -A 0.11 -c data:n $tempComplex $temp1
${tools_dir}/grib_set -r -s optimizeScaleFactor=1,decimalScaleFactor=1,bitsPerValue=23 $tempComplex $temp1
${tools_dir}/grib_compare -A 0.11 -c data:n $tempComplex $temp1

# A decimal scale factor whose power of ten is 0 in double precision is refused, instead of values which unpack as NaN
set +e
${tools_dir}/grib_set -s changeDecimalPrecision=-325 $tempComplex $temp1 > $tempLog 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "decimal scale factor -325 is out of range" $tempLog

# All values missing: a decimal precision asked for before that is not kept for the next values
awk 'BEGIN {
    printf "set decimalPrecision = 2; set missingValue = 9999; set values = {";
    for (i = 0; i < 496; i++) printf "%s9999", (i ? "," : "");
    print "};";
}' > $tempFilt
cat $tempFineFilt >> $tempFilt
${tools_dir}/grib_set -s packingType=grid_complex $ECCODES_SAMPLES_PATH/GRIB2.tmpl $temp1
${tools_dir}/grib_filter -o $temp2 $tempFilt $temp1
${tools_dir}/grib_compare -c data:n $tempFine $temp2

for gaps in 0 1; do
    # A smooth field with 496 values between 214 and 290, with and without missing values
    awk -v gaps=$gaps 'BEGIN {
        if (gaps) print "set bitmapPresent = 1; set missingValue = 9999;";
        printf "set values = {";
        for (i = 0; i < 496; i++) {
            v = 252 + 36 * sin(i / 60) + 2 * cos(i / 11);
            printf "%s%.5f", (i ? "," : ""), ((gaps && i % 7 == 3) ? 9999 : v);
        }
        print "}; write;";
    }' > $tempFilt
    ${tools_dir}/grib_filter -o $tempSimple $tempFilt $ECCODES_SAMPLES_PATH/GRIB2.tmpl

    for packing in grid_complex grid_complex_spatial_differencing; do
        ${tools_dir}/grib_set -s packingType=$packing $tempSimple $tempComplex
        grib_check_key_equals $tempComplex packingType $packing
        ${tools_dir}/grib_compare -A 0.002 -c data:n $tempSimple $tempComplex

        # The same values: nothing changes, however often they are packed
        cp $tempComplex $temp1
        for i in 1 2 3; do
            ${tools_dir}/grib_copy -r $temp1 $temp2
            cmp $tempComplex $temp2
            mv $temp2 $temp1
        done

        # Other units, there and back
        ${tools_dir}/grib_set -s scaleValuesBy=0.001 $tempComplex $temp1
        ${tools_dir}/grib_set -s scaleValuesBy=1000  $temp1       $temp2
        ${tools_dir}/grib_compare -A 0.002 -c data:n $tempComplex $temp2

        # A decimal precision
        ${tools_dir}/grib_set -s changeDecimalPrecision=2 $tempComplex $temp1
        grib_check_key_equals $temp1 decimalScaleFactor,binaryScaleFactor "2 0"
        ${tools_dir}/grib_compare -A 0.0051 -c data:n $tempComplex $temp1

        # A number of bits
        ${tools_dir}/grib_set -r -s bitsPerValue=8 $tempComplex $temp1
        grib_check_key_equals $temp1 decimalScaleFactor,binaryScaleFactor "0 -1"

        # The steps of 0.5 of these values are too large for other values
        ${tools_dir}/grib_set -s bitmapPresent=0 $temp1 $temp2
        ${tools_dir}/grib_filter -o $temp1 $tempFineFilt $temp2
        ${tools_dir}/grib_compare -c data:n $tempFine $temp1

        # Values which vary, set in a message whose values were constant
        ${tools_dir}/grib_set -s scaleValuesBy=0 $tempComplex $tempConst
        grib_check_key_equals $tempConst isConstant,packingType "1 $packing"
        ${tools_dir}/grib_filter -o $temp1 $tempFilt $tempConst
        ${tools_dir}/grib_compare -A 0.002 -c data:n $tempSimple $temp1
    done
done

# Clean up
rm -f $tempSimple $tempComplex $tempConst $tempFine $temp1 $temp2 $tempFilt $tempFineFilt $tempTenthsFilt $tempLog
