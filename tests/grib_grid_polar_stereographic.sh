#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.

. ./include.ctest.sh

if [ $HAVE_GEOGRAPHY -eq 0 ]; then
    exit 0
fi

# Define a common label for all the tmp files
label="grib_polar_stereographic_test"
tempFilt="temp.${label}.filt"
tempGrib="temp.${label}.grib"
tempOut="temp.${label}.out"

input=$ECCODES_SAMPLES_PATH/polar_stereographic_pl_grib2.tmpl

# Invoke Geoiterator
${tools_dir}/grib_get_data $input > $tempOut
# Nearest
${tools_dir}/grib_ls -l 60,0 $input

# Scanning mode
${tools_dir}/grib_get_data -s iScansNegatively=1 $input > $tempOut

# Projection centre flag
input_grib1=$ECCODES_SAMPLES_PATH/polar_stereographic_pl_grib1.tmpl
input_grib2=$ECCODES_SAMPLES_PATH/polar_stereographic_pl_grib2.tmpl
grib_check_key_equals $input_grib1 southPoleOnProjectionPlane 0
grib_check_key_equals $input_grib2 southPoleOnProjectionPlane 0

grib_check_key_equals $input_grib1 bipolarAndSymmetricProjection 0
grib_check_key_equals $input_grib2 bipolarAndSymmetricProjection 0


# Failing case
# -------------
${tools_dir}/grib_set -s shapeOfTheEarth=2 $input $tempGrib  # oblate earth
set +e
${tools_dir}/grib_get_data -L "%.6f %.6f" $tempGrib > $tempOut 2>&1
status=$?
set -e
if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
    [ $status -ne 0 ]
    grep -q "Only supported for spherical earth" $tempOut
else
    [ $status -eq 0 ]
    first=$(${tools_dir}/grib_get -F "%.6f" -p latitudeOfFirstGridPointInDegrees,longitudeOfFirstGridPointInDegrees $tempGrib)
    [ "$(sed -n 2p $tempOut | awk '{ print $1, $2 }')" = "$first" ]
fi

# Bad geography
set +e
${tools_dir}/grib_get_data -s Nx=1 $input > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Wrong number of points" $tempOut

# LoV with raw value 0x7fffffff is decoded as 'missing'. Used to hang
set +e
${tools_dir}/grib_get_data -s orientationOfTheGrid=2147483647 $input > $tempOut 2>&1
status=$?
set -e
if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
    [ $status -ne 0 ]
    grep -q "Key orientationOfTheGridInDegrees cannot be 'missing'" $tempOut
else
    # eckit::geo: the raw value is a valid angle (modulo 360)
    [ $status -eq 0 ]
fi


# Clean up
rm -f $tempFilt $tempGrib $tempOut
