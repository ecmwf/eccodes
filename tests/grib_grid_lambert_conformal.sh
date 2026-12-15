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
label="grib_lambert_conformal_test"
tempFilt="temp.${label}.filt"
tempGrib="temp.${label}.grib"
tempGrib2="temp.${label}.2.grib"
tempOut="temp.${label}.out"

input=$ECCODES_SAMPLES_PATH/GRIB2.tmpl

# Create a filter
cat > $tempFilt <<EOF
 set gridType="lambert";
 set numberOfDataPoints=294000;
 set shapeOfTheEarth=6;
 set Nx=588;
 set Ny=500;
 set latitudeOfFirstGridPoint=40442000;
 set longitudeOfFirstGridPoint=353559000;
 set LaD=60000000;
 set LoV=2200000;
 set Dx=2499000;
 set Dy=2499000;
 set Latin1=46401000;
 set Latin2=46401000;
 set numberOfValues=294000;
 write;
EOF

# Use filter on input to create a new Lambert conformal GRIB
${tools_dir}/grib_filter -o $tempGrib $tempFilt $input
if [ ! -f "$tempGrib" ]; then
   echo 'ERROR: Failed to create output GRIB from filter' >&2
   exit 1
fi
# Invoke Geoiterator on the newly created GRIB file
${tools_dir}/grib_get_data $tempGrib > $tempOut

${tools_dir}/grib_ls -l 50,0 $tempGrib

# Oblate earth
# --------------
cat > $tempFilt <<EOF
 set gridType="lambert";
 set numberOfDataPoints=294000;
 set Nx=588;
 set Ny=500;
 set latitudeOfFirstGridPoint=40442000;
 set longitudeOfFirstGridPoint=353559000;
 set LaD=60000000;
 set LoV=2200000;
 set Dx=2499000;
 set Dy=2499000;
 set Latin1=46401000;
 set Latin2=46401000;
 set shapeOfTheEarth=2;  # oblate earth
 set numberOfValues=294000;
 write;
EOF

# Use this filter and the input GRIB to create a new GRIB
${tools_dir}/grib_filter -o $tempGrib $tempFilt $input
if [ ! -f "$tempGrib" ]; then
   echo 'ERROR: Failed to create output GRIB from filter' >&2
   exit 1
fi
grib_check_key_equals $tempGrib 'earthIsOblate,earthMinorAxisInMetres,earthMajorAxisInMetres' '1 6356775 6378160'

# Invoke Geoiterator on the oblate lambert GRIB
${tools_dir}/grib_get_data $tempGrib > $tempOut

# Nearest neighbour on the oblate lambert GRIB
${tools_dir}/grib_ls -l 40.44,353.56 $tempGrib


# Nearest neighbour on a grid with fewer than 4 points
# -----------------------------------------------------
cat > $tempFilt <<EOF
 set gridType="lambert";
 set numberOfDataPoints=1;
 set shapeOfTheEarth=6;
 set Nx=1;
 set Ny=1;
 set latitudeOfFirstGridPoint=40442000;
 set longitudeOfFirstGridPoint=353559000;
 set LaD=60000000;
 set LoV=2200000;
 set Dx=2499000;
 set Dy=2499000;
 set Latin1=46401000;
 set Latin2=46401000;
 set numberOfValues=1;
 set values={273};
 write;
EOF
${tools_dir}/grib_filter -o $tempGrib $tempFilt $input
${tools_dir}/grib_ls -l 40.44,353.56 $tempGrib
# There is only one grid point: the other three neighbours must be empty placeholders
result=$(${tools_dir}/grib_get -F%.17g -l 40.44,353.56 $tempGrib | tr -s ' ' | sed -e 's/ *$//')
[ "$result" = "273 0 0 0" ]
result=$(${tools_dir}/grib_get -l 40.44,353.56,1 $tempGrib | tr -s ' ' | sed -e 's/ *$//')
[ "$result" = "273" ]


# Error conditions
# ----------------
set +e
${tools_dir}/grib_get_data -s Latin1=5000,Latin2=-5000 $tempGrib > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "standard parallels on opposite sides of equator" $tempOut


set +e
${tools_dir}/grib_get_data -s Ni=8 $tempGrib > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Wrong number of points" $tempOut

# Inverse projection fails: minor axis greater than major axis
${tools_dir}/grib_set -s shapeOfTheEarth=7,scaleFactorOfEarthMajorAxis=0,scaledValueOfEarthMajorAxis=6356752,scaleFactorOfEarthMinorAxis=0,scaledValueOfEarthMinorAxis=6378137 $tempGrib $tempGrib2
set +e
${tools_dir}/grib_get_data $tempGrib2 > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
    grep -q "Failed to compute the latitude angle" $tempOut
else
    grep -q "OblateSpheroid::R requires 0 < b <= a" $tempOut
fi
# The failed iterator must be released cleanly (no double free)
grib_check_key_equals $tempGrib2 isMessageValid 0



# Clean up
rm -f $tempFilt $tempGrib $tempGrib2 $tempOut
