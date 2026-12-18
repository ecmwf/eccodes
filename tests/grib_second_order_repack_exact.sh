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

# Repacking a simple packed field with many bits per value as second order packing must decode the same
# values (regression test suite ECC-406). With compilers whose default floating-point model is not IEEE
# (icc: -fp-model=fast, fused multiply-adds) the simple packing code (compiled with the IEEE options of
# ecpack_simple) and the legacy second order code rounded differently: values differed in the last bits.

label="grib_second_order_repack_exact_test"
tempFilter=temp.$label.filter
tempSimple=temp.$label.simple.grib
tempSecond=temp.$label.second.grib
sample=$ECCODES_SAMPLES_PATH/GRIB1.tmpl

for decimals in 10; do
    # Values between 0 and 0.14 (as ECC-406), with all digits
    awk -v D=$decimals 'BEGIN {
        printf "set Ni = 100; set Nj = 100; set bitsPerValue = 16;\n"
        printf "set values = {"
        for (i = 0; i < 10000; i++)
            printf "%s%.17g", (i ? "," : ""), ((i * 7919) % 10007) / 73000.0 + 1e-3 * sin(i)
        printf "};\n"
        printf "set changeDecimalPrecision = %d;\n", D
        printf "write;\n"
    }' > $tempFilter
    ${tools_dir}/grib_filter -o $tempSimple $tempFilter $sample
    grib_check_key_equals $tempSimple packingType,decimalScaleFactor "grid_simple $decimals"

    ${tools_dir}/grib_set -r -s packingType=grid_second_order $tempSimple $tempSecond
    grib_check_key_equals $tempSecond packingType "grid_second_order"
    # The same values (no tolerance)
    ${tools_dir}/grib_compare -b totalLength,section4Length,dataFlag $tempSimple $tempSecond
done

rm -f $tempFilter $tempSimple $tempSecond
