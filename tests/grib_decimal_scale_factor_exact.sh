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

# Simple packing with a decimal scale factor decodes ((code * 2^E) + R) * 10^-D with 10^-D computed by
# D divisions (codes_power), with IEEE arithmetic: the legacy code and ecpack_simple
# (ECCODES_USE_ECPACK_SIMPLE=1) decode the same values, and repacking as second order keeps them.
# With icx 2024.2.1 the legacy code decoded values a few ulps off: codes_power, a template in a header,
# was taken from a file compiled with the fast floating-point model of the compiler (reciprocal division).

label="grib_decimal_scale_factor_exact_test"
tempFilter=temp.$label.filter
tempSimple=temp.$label.simple.grib
tempSecond=temp.$label.second.grib
tempValues=temp.$label.values.txt
sample=$ECCODES_SAMPLES_PATH/GRIB1.tmpl

# Values between 0 and 0.14 with D=10: 31 bits per value
awk 'BEGIN {
    printf "set Ni = 100; set Nj = 100; set bitsPerValue = 16;\n"
    printf "set values = {"
    for (i = 0; i < 10000; i++)
        printf "%s%.17g", (i ? "," : ""), ((i * 7919) % 10007) / 73000.0
    printf "};\n"
    printf "set changeDecimalPrecision = 10;\n"
    printf "write;\n"
}' > $tempFilter
${tools_dir}/grib_filter -o $tempSimple $tempFilter $sample
grib_check_key_equals $tempSimple packingType,decimalScaleFactor,binaryScaleFactor,bitsPerValue "grid_simple 10 0 31"

echo 'print "[values%.17g!1]";' > $tempFilter
for sp in 0 1; do
    # Decoded values with IEEE arithmetic (reference: GCC on x86-64)
    ECCODES_USE_ECPACK_SIMPLE=$sp ${tools_dir}/grib_filter $tempFilter $tempSimple > $tempValues
    [ "`sed -n 2p $tempValues | tr -d ' '`" = "0.10847854610000003" ]
    [ "`sed -n 3p $tempValues | tr -d ' '`" = "0.079875946000000017" ]
    [ "`sed -n 54p $tempValues | tr -d ' '`" = "0.12903976440000003" ]
    [ "`sed -n 10000p $tempValues | tr -d ' '`" = "0.091739654500000031" ]

    # Repacked as second order: the same values
    ECCODES_USE_ECPACK_SIMPLE=$sp ${tools_dir}/grib_set -r -s packingType=grid_second_order $tempSimple $tempSecond
    ECCODES_USE_ECPACK_SIMPLE=$sp ${tools_dir}/grib_compare -b totalLength,section4Length,dataFlag $tempSimple $tempSecond
done

rm -f $tempFilter $tempSimple $tempSecond $tempValues
