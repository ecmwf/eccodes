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
label="grib_mercator_test"
tempOut="temp.${label}.out"
tempFilt="temp.${label}.filt"
tempGrib="temp.${label}.grib"

input=${data_dir}/mercator.grib2
grib_check_key_equals $input "gridType" "mercator"
${tools_dir}/grib_get_data $input > $tempOut
numlines=`wc -l $tempOut | awk '{print $1}'`
[ "$numlines" = "2465" ]     # 1 + numberOfDataPoints


# Check other iterator-related keys
cat > $tempFilt <<EOF
 print "[latLonValues]";
 print "[distinctLatitudes]";
 print "[distinctLongitudes]";
EOF

${tools_dir}/grib_filter $tempFilt $input > $tempOut

# Nearest function
${tools_dir}/grib_ls -l 19,-97,1 $input > $tempOut
grep -q "Point chosen #1 index=618" $tempOut

# Error conditions
# ----------------
input=${data_dir}/mercator.grib2
set +e
${tools_dir}/grib_get_data -s latitudeOfFirstGridPointInDegrees=90 $input > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
    grep -q "Transformation cannot be computed at the poles" $tempOut
else
    grep -q "first grid point is not projectable" $tempOut
fi

input=${data_dir}/mercator.grib2
set +e
${tools_dir}/grib_get_data -s Ni=1 $input > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Wrong number of points" $tempOut

# Inverse projection fails: minor axis greater than major axis
input=${data_dir}/mercator.grib2
${tools_dir}/grib_set -s shapeOfTheEarth=7,scaleFactorOfEarthMajorAxis=0,scaledValueOfEarthMajorAxis=6356752,scaleFactorOfEarthMinorAxis=0,scaledValueOfEarthMinorAxis=6378137 $input $tempGrib
set +e
${tools_dir}/grib_get_data $tempGrib > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
    grep -q "Failed to compute the latitude angle" $tempOut
else
    grep -q "OblateSpheroid::R requires 0 < b <= a" $tempOut
fi
# The failed iterator must be released cleanly (no double free)
grib_check_key_equals $tempGrib isMessageValid 0
# GRIB1: Ni and Nj are signed. Two negative dimensions have a positive product
input=${data_dir}/mercator.grib2
${tools_dir}/grib_set -s edition=1 $input $tempGrib
set +e
${tools_dir}/grib_get_data -s Ni=-56,Nj=-44 $tempGrib > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Keys Ni and Nj cannot be negative" $tempOut


# Clean up
rm -f $tempFilt $tempOut $tempGrib
