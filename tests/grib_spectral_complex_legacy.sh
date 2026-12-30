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

# This test compares the legacy code and the library with the legacy laplacian operator
# (not the one of ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal)
ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=legacy
export ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR

# The ecpack_spectral_complex library must encode and decode GRIB1 and GRIB2 spectral complex packing
# exactly like the legacy code (the default; ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1 selects the library)

label="grib_spectral_complex_legacy_test"
tempLib=temp.$label.lib.grib
tempLegacy=temp.$label.legacy.grib
tempDumpLib=temp.$label.lib.txt
tempDumpLegacy=temp.$label.legacy.txt
tempFilter=temp.$label.filter
tempFilterZero=temp.$label.zero.filter

# All decoded values with all digits
echo 'print "[values%.17g]";' > $tempFilter

files="spectral_complex.grib1 spherical_model_level.grib1 spherical_model_level.grib2
       spherical_pressure_level.grib1 spherical_pressure_level.grib2 test.grib1"

# Bits per value (odd ones included), the best-precision scaling, a decimal scale factor, another
# sub-truncation and the conversion between editions
settings="bitsPerValue=16 bitsPerValue=1 bitsPerValue=7 bitsPerValue=13 bitsPerValue=24
          optimizeScaleFactor=1,bitsPerValue=16 decimalScaleFactor=2 subSetJ=10,subSetK=10,subSetM=10
          edition=2 edition=1"
# At most 31 bits per value where long has 32 bits
[ $ECCODES_ON_WINDOWS -eq 1 ] || settings="$settings bitsPerValue=32"

for f in $files; do
    for s in $settings; do
        ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1 ${tools_dir}/grib_set -r -s $s ${data_dir}/$f $tempLib
        ${tools_dir}/grib_set -r -s $s ${data_dir}/$f $tempLegacy
        if ! cmp -s $tempLib $tempLegacy; then
            echo "Different encoding of $f with $s:"
            ${tools_dir}/grib_compare -b totalLength $tempLib $tempLegacy || true
            exit 1
        fi
    done

    # Decoding: the same values
    ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1 ${tools_dir}/grib_filter $tempFilter ${data_dir}/$f > $tempDumpLib
    ${tools_dir}/grib_filter $tempFilter ${data_dir}/$f > $tempDumpLegacy
    if ! cmp -s $tempDumpLib $tempDumpLegacy; then
        echo "Different decoding of $f"
        exit 1
    fi
done

# GRIBEX mode (the laplacian operator of the message is kept)
for f in spherical_model_level.grib1 spherical_pressure_level.grib1; do
    ECCODES_GRIBEX_MODE_ON=1 ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1 ${tools_dir}/grib_set -r -s bitsPerValue=16 ${data_dir}/$f $tempLib
    ECCODES_GRIBEX_MODE_ON=1 ${tools_dir}/grib_set -r -s bitsPerValue=16 ${data_dir}/$f $tempLegacy
    cmp $tempLib $tempLegacy
done

# ECC-2381: a field zero-padded to a higher truncation (T21 in T63, JS=20: one packed row is not zero).
# No fit of the laplacian operator is possible: it is 1
sample=$ECCODES_SAMPLES_PATH/sh_ml_grib2.tmpl
J=`${tools_dir}/grib_get -p J $sample`
echo 'print "[values%.17g!1]";' > $tempFilter
${tools_dir}/grib_filter $tempFilter $sample | awk -v J=$J -v keep=21 '
    NF { v[nv++] = $1 }
    END {
        print "set JS=20; set KS=20; set MS=20;"
        printf "set values = {"
        i = 0
        for (m = 0; m <= J; m++)
            for (n = m; n <= J; n++)
                for (c = 0; c < 2; c++) {
                    printf "%s%s", (i ? "," : ""), (n <= keep ? v[i] : 0)
                    i++
                }
        print "};"
        print "write;"
        if (i != nv) { print "Got " nv " values, expected " i > "/dev/stderr"; exit 1 }
    }' > $tempFilterZero
ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1 ${tools_dir}/grib_filter -o $tempLib $tempFilterZero $sample
${tools_dir}/grib_filter -o $tempLegacy $tempFilterZero $sample
grib_check_key_equals $tempLegacy laplacianOperator 1
grib_check_key_equals $tempLib laplacianOperator 1
cmp $tempLib $tempLegacy

# The keys describe more data than the message contains (the truncation set to more than the
# data, before the values are): the missing bytes are decoded as zeros. The legacy code read past
# the message (heap-buffer-overflow with the address sanitizer, a crash with the thread sanitizer)
echo 'print "[values%.17g]";' > $tempFilter
for J in 100 300; do
    ${tools_dir}/grib_set -s J=$J,K=$J,M=$J $ECCODES_SAMPLES_PATH/sh_ml_grib1.tmpl $tempLib
    ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1 ${tools_dir}/grib_filter $tempFilter $tempLib > $tempDumpLib
    ${tools_dir}/grib_filter $tempFilter $tempLib > $tempDumpLegacy
    cmp $tempDumpLib $tempDumpLegacy
done

rm -f $tempLib $tempLegacy $tempDumpLib $tempDumpLegacy $tempFilter $tempFilterZero
