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

if [ $HAVE_GEOGRAPHY -eq 0 ]; then
    exit 0
fi

label="grib_iterator_fail_test"
tempText=temp.$label.txt
tempGrib=temp.$label.grib

# Badly encoded Gaussian sub area
# --------------------------------
tempFilt=temp.${label}.filt
cat > $tempFilt <<EOF
    meta pl1 element(pl, 1);
    set pl1 = 0;
    write;
EOF
input=$data_dir/reduced_gaussian_sub_area.grib2
${tools_dir}/grib_filter -o $tempGrib $tempFilt $input
set +e
${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "pl array" $tempText

# A parallel with a single point
cat > $tempFilt <<EOF
    meta pl1 element(pl, 1);
    set pl1 = 1;
    write;
EOF
${tools_dir}/grib_filter -o $tempGrib $tempFilt $input
set +e
${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
    grep -q "Invalid pl array: entry at index=1" $tempText
else
    grep -q "Wrong number of points" $tempText
fi
rm -f $tempFilt

# Reduced Gaussian with an empty pl array
# ---------------------------------------
${tools_dir}/grib_set -s Nj=0 $samp_dir/reduced_gg_pl_32_grib2.tmpl $tempGrib
set +e
${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "pl array cannot be empty" $tempText


# Reduced Gaussian: more rows in the pl array than Gaussian latitudes (2N)
# ------------------------------------------------------------------------
for sets in "N=8" "N=8,latitudeOfFirstGridPointInDegrees=0"; do
    ${tools_dir}/grib_set -s $sets $samp_dir/reduced_gg_pl_32_grib2.tmpl $tempGrib
    set +e
    ${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
        grep -q "Invalid pl array" $tempText
    else
        grep -q "Grid description is wrong or inconsistent" $tempText
    fi
done


# Badly encoded reduced lat/lon grid
# -----------------------------------
# The pl array has more points than numberOfDataPoints
tempFilt=temp.${label}.filt
cat > $tempFilt <<EOF
    meta pl0 element(pl, 0);
    set pl0 = 1000;
    write;
EOF
input=$samp_dir/reduced_ll_sfc_grib2.tmpl
${tools_dir}/grib_filter -o $tempGrib $tempFilt $input
set +e
${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
    grep -q "Sum of pl array" $tempText
else
    grep -q "Wrong number of points" $tempText
fi
rm -f $tempFilt


# ECC-1642: badly encoded regular grids
# -------------------------------------
${tools_dir}/grib_set -s Ni=33 $samp_dir/GRIB2.tmpl $tempGrib
set +e
${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Grid description is wrong or inconsistent" $tempText

# Bad Ni
${tools_dir}/grib_set -s Ni=MISSING $samp_dir/GRIB2.tmpl $tempGrib
set +e
${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Grid description is wrong or inconsistent" $tempText

# Reduced lat/lon grid without a pl array
${tools_dir}/grib_set -s numberOfOctectsForNumberOfPoints=4 $samp_dir/reduced_ll_sfc_grib2.tmpl $tempGrib
set +e
${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Error instantiating iterator latlon_reduced" $tempText


# Regular Gaussian grid: N too large (2*N does not fit in 32 bits)
# The ecCodes geoiterator: eckit::geo computes the 2N Gaussian latitudes of the grid (tens of GB)
${tools_dir}/grib_set -s N=2147483652 $samp_dir/regular_gg_sfc_grib2.tmpl $tempGrib
set +e
ECCODES_ECKIT_GEO=0 ${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -Eq "Invalid grid: N=(2147483652|2147483647)" $tempText
grep -q "Grid description is wrong or inconsistent" $tempText


# Reduced Gaussian grid: N too large. Its Gaussian latitudes would take tens of GB, and years to compute
${tools_dir}/grib_set -s N=2147483652 $samp_dir/reduced_gg_pl_32_grib2.tmpl $tempGrib
set +e
ECCODES_ECKIT_GEO=0 ${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid grid: N=2147483652" $tempText
set +e
${tools_dir}/grib_get -p global $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "N=2147483652 should be between 1 and 65535" $tempText


# Regular Gaussian: first latitude north of all the Gaussian latitudes
${tools_dir}/grib_set -s latitudeOfFirstGridPointInDegrees=90 $samp_dir/regular_gg_sfc_grib2.tmpl $tempGrib
set +e
${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
    [ $status -ne 0 ]
    grep -q "Failed to find index for latitude" $tempText
else
    # eckit::geo: the area is cropped to the Gaussian latitudes, all of them
    [ $status -eq 0 ]
fi

# Regular Gaussian: first latitude south of all the Gaussian latitudes
${tools_dir}/grib_set -s latitudeOfFirstGridPointInDegrees=-90 $samp_dir/regular_gg_sfc_grib2.tmpl $tempGrib
set +e
${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
    grep -q "Failed to find index for latitude" $tempText
else
    grep -q "Grid description is wrong or inconsistent" $tempText
fi


set +e
${tools_dir}/grib_ls -s Ni=missing  -j -p latLonValues $data_dir/sample.grib2 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
cat $tempText
grep -q "latlonvalues: Unable to create iterator" $tempText

# Negative number of points (Nj is a signed key in GRIB1 regular Gaussian grids)
# ------------------------------------------------------------------------------
${tools_dir}/grib_set -s packingType=grid_ieee,Nj=-64 $samp_dir/regular_gg_pl_grib1.tmpl $tempGrib
set +e
${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Problem with calculation of geographic attributes" $tempText
# Iterator without decoding the values
grib_check_key_equals $tempGrib isMessageValid 0
${tools_dir}/grib_get -p isMessageValid $tempGrib 2>$tempText
if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
    grep -q "Error instantiating iterator gaussian (Problem with calculation of geographic attributes)" $tempText
else
    grep -q "Error instantiating iterator (Problem with calculation of geographic attributes)" $tempText
fi

# ------------------------
# non-existing key
# ------------------------
input=$data_dir/sample.grib2
${tools_dir}/grib_get_data -f -p nonexistingkey $input > $tempText
grep -q "not found" $tempText


# ------------------------
# Bad options
# ------------------------
input=$data_dir/sample.grib2
set +e
${tools_dir}/grib_get_data -Lxxx $input > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Invalid lats/lons format option" $tempText


# ------------------------
# Unreadable message
# ------------------------
echo GRIB > $tempGrib
set +e
${tools_dir}/grib_get_data $tempGrib > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
cat $tempText
grep -q "unreadable message" $tempText


# Bad -s
set +e
${tools_dir}/grib_get_data -s blah=999 $data_dir/sample.grib2 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Key/value not found" $tempText

# Bad -p
set +e
${tools_dir}/grib_get_data -f -p values $data_dir/sample.grib2 > $tempText 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Passed array is too small" $tempText


# Clean up
rm -f $tempText $tempGrib
