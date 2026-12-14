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

if [ $HAVE_GEOGRAPHY -ne 1 ]; then
    echo "$0: This test is disabled when HAVE_GEOGRAPHY=OFF"
    exit 0
fi

label="grib_gridSpec_test"
tempGrib=temp.$label.grib
tempFilt=temp.$label.filt
tempText=temp.$label.txt

# # Key is not there for spectral data (only gridded)
# infile=$ECCODES_SAMPLES_PATH/sh_ml_grib2.tmpl
# result=$( ${tools_dir}/grib_get -fp gridSpec $infile )
# [ "$result" = "not_found" ]

if [ $HAVE_ECKIT_GEO -ne 1 ]; then
    echo "$0: This test is disabled when HAVE_ECKIT_GEO=OFF"
    exit 0
fi

# Check env. variable too
if [ "${ECCODES_ECKIT_GEO:-0}" -eq 0 ]
then
    echo "$0: This test is disabled (env. variable ECCODES_ECKIT_GEO=0)"
    exit 0
fi
set -u

# Decode gridSpec
# ----------------
infile=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
${tools_dir}/grib_get -p gridSpec $infile
grib_check_key_equals $infile gridSpec '{"area":[60,0,0,30],"grid":[2,2]}'

infile=$ECCODES_SAMPLES_PATH/gg_sfc_grib2.tmpl
${tools_dir}/grib_get -p gridSpec $infile
grib_check_key_equals $infile gridSpec '{"grid":"N48"}'

infile=$ECCODES_SAMPLES_PATH/gg_sfc_grib2.tmpl
${tools_dir}/grib_set -s gridSpec='{grid:N32}' $infile $tempGrib
# ${tools_dir}/grib_ls -jn geography $infile $tempGrib
grib_check_key_equals $tempGrib N,Nj '32 64'
# ${tools_dir}/grib_compare $infile $tempGrib


# Encode gridSpec
# ----------------
infile=${data_dir}/missing.grib2
cat >$tempFilt<<EOF
    # Decode the current gridSpec
    transient gs_from_msg1 = gridSpec;

    # Feed it to the encoder
    set gridSpec=gs_from_msg1;
    # Decode it again
    transient gs_from_msg2 = gridSpec;

    print "[gs_from_msg1=]";
    print "[gs_from_msg2=]";
    # The two should be the same
    assert( gs_from_msg1 is gs_from_msg2 );
    write;
EOF
${tools_dir}/grib_filter -o $tempGrib $tempFilt $infile
# the same geometry, the values a constant field (for the caller to replace)
${tools_dir}/grib_compare -c geography:n -b shapeOfTheEarth $infile $tempGrib  # the missing.grib2 has shapeOfTheEarth=0, the new one has shapeOfTheEarth=6
grib_check_key_equals $tempGrib min,max,bitmapPresent,numberOfValues '0 0 0 496'
rm -f $tempGrib

# Can encode and decode in one step!
infile=${data_dir}/missing.grib2
cat >$tempFilt<<EOF
    set gridSpec = gridSpec;
    write;
EOF
ECCODES_DEBUG=-1 ${tools_dir}/grib_filter -o $tempGrib $tempFilt $infile > $tempText 2>&1
${tools_dir}/grib_compare -c geography:n -b shapeOfTheEarth $infile $tempGrib
grep -q "ECCODES DEBUG grib_set_from_grid_spec: grib_set_values, setting 17 key/value pairs" $tempText


# Error conditions
# ----------------
infile=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
set +e
${tools_dir}/grib_set -s gridSpec='{grid:X99}' $infile $tempGrib 2>$tempText
status=$?
set -e
[ $status -ne 0 ]


# ECC-2318: a degenerate grid (a single point in a direction)
# -----------------------------------------------------------------------
# Such a grid keeps the increment given in that direction, if any (0 otherwise), decoding and encoding.
# The sample is a regular_ll grid, area = [60,0,0,30], increments = 2/2 degrees
sample=$ECCODES_SAMPLES_PATH/GRIB2.tmpl

# Decoding: a single row (Nj=1), a single column (Ni=1) and a single point (Ni=Nj=1), and increments not given
for setKeysResult in \
    'Ni=16,Nj=1,numberOfDataPoints=16,latitudeOfLastGridPointInDegrees=60|{"area":[60,0,60,30],"grid":[2,2]}' \
    'Ni=1,Nj=31,numberOfDataPoints=31,longitudeOfLastGridPointInDegrees=0|{"area":[60,0,0,0],"grid":[2,2]}' \
    'Ni=1,Nj=1,numberOfDataPoints=1,latitudeOfLastGridPointInDegrees=60,longitudeOfLastGridPointInDegrees=0|{"area":[60,0,60,0],"grid":[2,2]}' \
    'ijDirectionIncrementGiven=0,Ni=16,Nj=1,numberOfDataPoints=16,latitudeOfLastGridPointInDegrees=60|{"area":[60,0,60,30],"grid":[2,0]}'
do
    setKeys=$(echo $setKeysResult | cut -d'|' -f1)
    expectedSpec=$(echo $setKeysResult | cut -d'|' -f2)
    set +e
    ${tools_dir}/grib_set -s $setKeys $sample $tempGrib
    ${tools_dir}/grib_get -p gridSpec $tempGrib > $tempText
    status=$?
    set -e
    [ $status -eq 0 ]
    cat $tempText
    grep -F -q "$expectedSpec" $tempText
done
rm -f $tempGrib

# Encoding: an explicitly degenerate spec, and an area with no extent
for spec in \
    '{"area":[0,0,0,0],"grid":[0,0]}|{"area":[0,0,0,0],"grid":[0,0]}' \
    '{"area":[0,0,0,0],"grid":[1,1]}|{"area":[0,0,0,0],"grid":[1,1]}' \
    '{"area":[60,0,60,30],"grid":[2,2]}|{"area":[60,0,60,30],"grid":[2,2]}' \
    '{"area":[60,0,0,0],"grid":[2,2]}|{"area":[60,0,0,0],"grid":[2,2]}'
do
    setKeys=$(echo $spec | cut -d'|' -f1)
    expectedSpec=$(echo $spec | cut -d'|' -f2)
    set +e
    ${tools_dir}/grib_set -s gridSpec="$setKeys" $sample $tempGrib
    ${tools_dir}/grib_get -p gridSpec $tempGrib > $tempText
    status=$?
    set -e
    [ $status -eq 0 ]
    grep -F -q $expectedSpec $tempText
done
rm -f $tempGrib

# Grids that do not carry increments in their spec are unaffected
grib_check_key_equals $ECCODES_SAMPLES_PATH/gg_sfc_grib2.tmpl gridSpec '{"grid":"N48"}'
grib_check_key_equals $sample gridSpec '{"area":[60,0,0,30],"grid":[2,2]}'


# A list of points: the message refers to them by the uid eckit::geo caches their coordinates under (in a cache of
# this test, where another process, grib_get, finds them; unless eckit::geo writes no cache)
tempCache=temp.$label.cache
rm -rf $tempCache
export ECKIT_GEO_CACHING=1 ECKIT_GEO_CACHE_PATH=$PWD/$tempCache
${tools_dir}/grib_set -s gridSpec='{"latitudes":[1,2,3],"longitudes":[4,5,6]}' $infile $tempGrib
grib_check_key_equals $tempGrib numberOfDataPoints 3
uid=$(${tools_dir}/grib_get -p uuidOfHGrid $tempGrib)
[ "$uid" != "00000000000000000000000000000000" ]
if [ -n "$(find $tempCache -type f 2>/dev/null)" ]; then
    ${tools_dir}/grib_get -p gridSpec $tempGrib > $tempText
    grep -F -q "$uid" $tempText
fi
unset ECKIT_GEO_CACHING ECKIT_GEO_CACHE_PATH
rm -rf $tempCache

# Rotated grids: first/last grid points in the grid's own (unrotated) frame, not the geographic one
# ----------------
infile=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
${tools_dir}/grib_set -s gridSpec='{"area":[26.65,5.75,-13.25,30.45],"grid":[0.1,0.1],"rotation":[-22,320]}' $infile $tempGrib
grib_check_key_equals $tempGrib gridType,Ni,Nj 'rotated_ll 248 400'
grib_check_key_equals $tempGrib latitudeOfFirstGridPointInDegrees,longitudeOfFirstGridPointInDegrees '26.65 5.75'
grib_check_key_equals $tempGrib latitudeOfLastGridPointInDegrees,longitudeOfLastGridPointInDegrees '-13.25 30.45'
grib_check_key_equals $tempGrib latitudeOfSouthernPoleInDegrees,longitudeOfSouthernPoleInDegrees '-22 320'

infile=$ECCODES_SAMPLES_PATH/regular_gg_sfc_grib2.tmpl
${tools_dir}/grib_set -s gridSpec='{"grid":"F48","rotation":[-40,22]}' $infile $tempGrib
grib_check_key_equals $tempGrib gridType,latitudeOfFirstGridPointInDegrees,longitudeOfFirstGridPointInDegrees 'rotated_gg 88.5722 0'

infile=$ECCODES_SAMPLES_PATH/reduced_gg_sfc_grib2.tmpl
${tools_dir}/grib_set -s gridSpec='{"grid":"O80","rotation":[-40,22]}' $infile $tempGrib
grib_check_key_equals $tempGrib gridType,latitudeOfFirstGridPointInDegrees,longitudeOfFirstGridPointInDegrees 'reduced_rotated_gg 89.1415 0'


# Setting gridSpec keeps the packing's bitsPerValue (the values become a constant field, for the caller to replace)
# ----------------
infile=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
${tools_dir}/grib_set -s bitsPerValue=16 $infile $tempGrib.in
${tools_dir}/grib_set -s gridSpec='{"grid":"O32"}' $tempGrib.in $tempGrib
grib_check_key_equals $tempGrib gridType,bitsPerValue 'reduced_gg 16'
rm -f $tempGrib.in

# Clean up
rm -f $tempGrib $tempFilt $tempText
