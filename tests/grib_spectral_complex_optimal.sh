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

# ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR selects the laplacian operator of spectral complex packing: legacy (the
# default, the fit of legacy ecCodes) or optimal (the smallest expected error, ECC-2393)

label="grib_spectral_complex_optimal_test"
tempOptimal=temp.$label.optimal.grib
tempLegacy=temp.$label.legacy.grib
tempOutOptimal=temp.$label.optimal.txt
tempOutLegacy=temp.$label.legacy.txt
tempDumpOptimal=temp.$label.optimal.dump
tempDumpLegacy=temp.$label.legacy.dump
tempFilter=temp.$label.filter
tempErr=temp.$label.err

files="spectral_complex.grib1 spherical_model_level.grib1 spherical_model_level.grib2
       spherical_pressure_level.grib1 spherical_pressure_level.grib2"
paths=""
for f in $files; do
    paths="$paths ${data_dir}/$f"
done

# 1. Both operators: every packed coefficient within one step, the operator on the lattice
ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal $EXEC ${test_dir}/grib_spectral_complex_optimal $paths > $tempOutOptimal
ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=legacy $EXEC ${test_dir}/grib_spectral_complex_optimal $paths > $tempOutLegacy
cat $tempOutOptimal

# 2. Fields that were never packed: the optimal operator has the smaller error
grep '^synthetic' $tempOutOptimal | while read -r tag edition bits P rms; do
    legacy=$(grep "^synthetic $edition $bits " $tempOutLegacy)
    set -- $legacy
    legacyP=$4
    legacyRms=$5
    echo "GRIB$edition $bits bits: optimal P=$P rms=$rms, legacy P=$legacyP rms=$legacyRms"
    awk -v a="$rms" -v b="$legacyRms" 'BEGIN { exit !(a <= b) }'
done

# The best-precision scaling (optimizeScaleFactor=1) has an error at most as large as the
# scaling with the given bits per value, also with the optimal operator
ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal $EXEC ${test_dir}/grib_optimize_scaling_sh

# 3. The operator is stored in the message
for f in $files; do
    ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal ${tools_dir}/grib_set -r -s bitsPerValue=16 ${data_dir}/$f $tempOptimal
    ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=legacy ${tools_dir}/grib_set -r -s bitsPerValue=16 ${data_dir}/$f $tempLegacy
    po=$(${tools_dir}/grib_get -p laplacianOperator $tempOptimal | head -1)
    pl=$(${tools_dir}/grib_get -p laplacianOperator $tempLegacy | head -1)
    echo "$f: laplacianOperator optimal $po, legacy $pl"
    # Decoding does not depend on ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR
    echo 'print "[values%.17g]";' > $tempFilter
    ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal ${tools_dir}/grib_filter $tempFilter $tempOptimal > $tempDumpOptimal
    ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=legacy ${tools_dir}/grib_filter $tempFilter $tempOptimal > $tempDumpLegacy
    cmp $tempDumpOptimal $tempDumpLegacy
done

# 4. legacy and unset: the same messages, also with the library
for f in $files; do
    ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=legacy ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1 ${tools_dir}/grib_set -r -s bitsPerValue=12 ${data_dir}/$f $tempOptimal
    env -u ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR -u ECCODES_USE_ECPACK_SPECTRAL_COMPLEX ${tools_dir}/grib_set -r -s bitsPerValue=12 ${data_dir}/$f $tempLegacy
    cmp $tempOptimal $tempLegacy
done

# 5. GRIBEX mode and a fixed operator (ECC-2366): the operator is kept, the same messages
for f in spherical_model_level.grib1 spherical_pressure_level.grib1; do
    ECCODES_GRIBEX_MODE_ON=1 ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal ${tools_dir}/grib_set -r -s bitsPerValue=16 ${data_dir}/$f $tempOptimal
    ECCODES_GRIBEX_MODE_ON=1 ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=legacy ${tools_dir}/grib_set -r -s bitsPerValue=16 ${data_dir}/$f $tempLegacy
    cmp $tempOptimal $tempLegacy
done
# spectral_complex.grib1 is geopotential on a model level: the fixed operator 0.5
ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal ${tools_dir}/grib_set -r -s bitsPerValue=16 ${data_dir}/spectral_complex.grib1 $tempOptimal
p=$(${tools_dir}/grib_get -p laplacianOperator $tempOptimal)
[ "$p" = "0.5" ]

# 6. An unknown value: encoding fails, decoding works
set +e
ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=best ${tools_dir}/grib_set -r -s bitsPerValue=16 ${data_dir}/spherical_model_level.grib1 $tempOptimal 2> $tempErr
status=$?
set -e
[ $status -ne 0 ]
grep -q "ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR" $tempErr
ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=best ${tools_dir}/grib_get -p laplacianOperator ${data_dir}/spherical_model_level.grib1 > /dev/null
echo 'print "[values%.17g]";' > $tempFilter
for f in spherical_model_level.grib1 spherical_model_level.grib2; do
    ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=best ${tools_dir}/grib_filter $tempFilter ${data_dir}/$f > $tempDumpOptimal
    ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=legacy ${tools_dir}/grib_filter $tempFilter ${data_dir}/$f > $tempDumpLegacy
    cmp $tempDumpOptimal $tempDumpLegacy
done

# 7. Errors: the same exit status in all modes (ECC-246: 64 bits per value cannot be coded)
for bits in 64 0; do
    set +e
    env -u ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR -u ECCODES_USE_ECPACK_SPECTRAL_COMPLEX ${tools_dir}/grib_set -r -s bitsPerValue=$bits ${data_dir}/spherical_model_level.grib1 $tempLegacy 2> /dev/null
    s1=$?
    env -u ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1 ${tools_dir}/grib_set -r -s bitsPerValue=$bits ${data_dir}/spherical_model_level.grib1 $tempLegacy 2> /dev/null
    s2=$?
    ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal ${tools_dir}/grib_set -r -s bitsPerValue=$bits ${data_dir}/spherical_model_level.grib1 $tempLegacy 2> /dev/null
    s3=$?
    set -e
    echo "bitsPerValue=$bits: exit status legacy $s1, library $s2, optimal $s3"
    [ $s1 -eq $s2 ]
    [ $s1 -eq $s3 ]
done

rm -f $tempOptimal $tempLegacy $tempOutOptimal $tempOutLegacy $tempDumpOptimal $tempDumpLegacy $tempFilter $tempErr
