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

label="grib_nearest_test"
temp=temp.$label.txt
tempGrib=temp.$label.grib
tempRef=temp.$label.ref
tempFilt=temp.$label.filt
input_grb=${data_dir}/reduced_gaussian_pressure_level.grib1

# Nearest with decoding the data values
# --------------------------------------
$EXEC ${test_dir}/grib_nearest_test $input_grb > $temp
cat > $tempRef <<EOF
ordering by param,step
1 fields in the fieldset
n,step,param
1 0 t  
Idx	lat	lon	dist	val
4839	-40.46	18.00	259.679	285.527
4838	-40.46	15.00	51.5268	284.074
4719	-37.67	18.00	366.445	289.621
4718	-37.67	15.00	258.597	289.027

EOF
diff $tempRef $temp

# Nearest without decoding the data values
# ----------------------------------------
$EXEC ${test_dir}/grib_nearest_test -n $input_grb > $temp
cat > $tempRef <<EOF
ordering by param,step
1 fields in the fieldset
n,step,param
1 0 t  
Idx	lat	lon	dist
4839	-40.46	18.00	259.679
4838	-40.46	15.00	51.5268
4719	-37.67	18.00	366.445
4718	-37.67	15.00	258.597

EOF
diff $tempRef $temp

$EXEC ${test_dir}/grib_nearest_test -n $ECCODES_SAMPLES_PATH/polar_stereographic_pl_grib2.tmpl


# ECC-1295: regular lat/lon on ellipsoid
# ----------------------------------------
sample2=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
${tools_dir}/grib_set -s shapeOfTheEarth=2 $sample2 $tempGrib
grib_check_key_equals $sample2  earthIsOblate 0
grib_check_key_equals $tempGrib earthIsOblate 1
${tools_dir}/grib_ls -l 0,0 $tempGrib

# reduced lat/lon on ellipsoid
# ----------------------------------------
sample2=$ECCODES_SAMPLES_PATH/reduced_ll_sfc_grib2.tmpl
${tools_dir}/grib_set -s shapeOfTheEarth=4 $sample2 $tempGrib
grib_check_key_equals $sample2  earthIsOblate 0
grib_check_key_equals $tempGrib earthIsOblate 1
${tools_dir}/grib_ls -l 0,0 $tempGrib

# reduced lat/lon with an empty row and a row of one point
# ---------------------------------------------------------
cat > $tempFilt <<EOF
  set Nj = 5;
  set jDirectionIncrementInDegrees = 45;
  set pl = {4, 0, 8, 8, 1};
  set values = {1,2,3,4, 5,6,7,8,9,10,11,12, 13,14,15,16,17,18,19,20, 21};
  write;
EOF
for sample in reduced_ll_sfc_grib1.tmpl reduced_ll_sfc_grib2.tmpl; do
    ${tools_dir}/grib_filter -o $tempGrib $tempFilt $ECCODES_SAMPLES_PATH/$sample
    ${tools_dir}/grib_ls -l -40,50,1 $tempGrib > $temp
    grep -q "Grid Point chosen #2 index=13 latitude=-45.00 longitude=45.00 " $temp
    ${tools_dir}/grib_ls -l -80,200,1 $tempGrib > $temp
    grep -q "Grid Point chosen #1 index=20 latitude=-90.00 longitude=0.00 " $temp
done

# reduced lat/lon whose last longitude is more than two increments short of 360
# ------------------------------------------------------------------------------
sample2=$ECCODES_SAMPLES_PATH/reduced_ll_sfc_grib2.tmpl
${tools_dir}/grib_set -s longitudeOfLastGridPointInDegrees=359 $sample2 $tempGrib
${tools_dir}/grib_ls -l 30.3,120.2,1 $tempGrib > $temp
grep -q "Grid Point chosen #1 index=77051 latitude=30.24 longitude=120.22 " $temp

# regular gaussian on ellipsoid
# ----------------------------------------
sample2=$ECCODES_SAMPLES_PATH/regular_gg_pl_grib2.tmpl
${tools_dir}/grib_set -s shapeOfTheEarth=5 $sample2 $tempGrib
grib_check_key_equals $sample2   earthIsOblate 0
grib_check_key_equals $tempGrib  earthIsOblate 1
${tools_dir}/grib_ls -l 0,0 $tempGrib

# reduced gaussian on ellipsoid
# ----------------------------------------
sample2=$ECCODES_SAMPLES_PATH/reduced_gg_pl_48_grib2.tmpl
${tools_dir}/grib_set -s shapeOfTheEarth=5 $sample2 $tempGrib
grib_check_key_equals $sample2  earthIsOblate 0
grib_check_key_equals $tempGrib earthIsOblate 1
${tools_dir}/grib_ls -l 0,0 $tempGrib



# IEEE regular lat/lon
# ----------------------------------------
input_grb=${data_dir}/grid_ieee.grib
${tools_dir}/grib_get -F%.3g -l 70,345.2,1 $input_grb > $temp
grep -q "3.24e-08" $temp
${tools_dir}/grib_ls -l 70,345.2,1 $input_grb > $temp
grep -q "Grid Point chosen #4 index=0 " $temp


# CCSDS regular lat/lon
# ----------------------------------------
if [ $HAVE_AEC -eq 1 ]; then
    input_grb=${data_dir}/ccsds.grib2
    ${tools_dir}/grib_get -l 79.0,203.0,1 $input_grb > $temp
    grep -q "103484" $temp
    ${tools_dir}/grib_ls -l 79.0,203.0,1 $input_grb > $temp
    grep -q "Grid Point chosen #2 index=4163 " $temp

    # Constant field
    input_grb=${samp_dir}/ccsds_grib2.tmpl
    ${tools_dir}/grib_get -l 0,0,1 $input_grb > $temp
    grep -q "1" $temp
fi

# JPEG regular lat/lon
# ----------------------------------------
if [ $HAVE_JPEG -eq 1 ]; then
    input_grb=${data_dir}/jpeg.grib2
    res=$(${tools_dir}/grib_get -l 0,0,1 $input_grb | tr -d ' ')
    [ "$res" = "101309" ]
fi

# GRIB2 Complex packing regular lat/lon
# ----------------------------------------
input_grb=${data_dir}/sample.grib2
${tools_dir}/grib_set -r -s packingType=grid_complex $input_grb $tempGrib
${tools_dir}/grib_get -F%3.6g -l 0,0,1 $tempGrib > $temp
grep -q "300.119" $temp
${tools_dir}/grib_ls -l 0,0,1 $tempGrib > $temp
grep -q "Grid Point chosen #2 index=480 " $temp


# Subarea: Reduced Gaussian grid
# ------------------------------
input_grb=${data_dir}/reduced_gaussian_sub_area.grib1
${tools_dir}/grib_get -F%3.6g -l 89.656,220,1 $input_grb > $temp
grep -q "274.038" $temp
${tools_dir}/grib_ls -l 89.656,220,1 $input_grb > $temp
grep -q "Grid Point chosen #1 index=0 " $temp

${tools_dir}/grib_ls -l 0.225,399.6,1 $input_grb > $temp
grep -q "Grid Point chosen #1 index=53563 " $temp

${tools_dir}/grib_get -F%3.6g -l 11.91,366.3,1 $input_grb > $temp
grep -q "299.632" $temp
${tools_dir}/grib_ls -l 11.91,366.3,1 $input_grb > $temp
grep -q "Grid Point chosen #1 index=43089 " $temp

# Subarea after a global field in the same file: it must not be searched as if it were global
cat ${data_dir}/reduced_gaussian_pressure_level.grib1 $input_grb > $tempGrib
${tools_dir}/grib_get -F%3.6g -l 11.91,366.3,1 $tempGrib > $temp
grep -q "299.632" $temp
${tools_dir}/grib_ls -l 11.91,366.3,1 $tempGrib > $temp
grep -q "Grid Point chosen #1 index=43089 " $temp


# Regular grid with a single column (Ni=1)
# ----------------------------------------
for sample1 in regular_ll_sfc_grib1.tmpl regular_gg_sfc_grib1.tmpl; do
    # The last longitude is the first one, as eckit::geo checks the grid against the area
    lon1=`${tools_dir}/grib_get -p longitudeOfFirstGridPointInDegrees $ECCODES_SAMPLES_PATH/$sample1`
    ${tools_dir}/grib_set -s Ni=1,longitudeOfLastGridPointInDegrees=$lon1 $ECCODES_SAMPLES_PATH/$sample1 $tempGrib
    grib_check_key_equals $tempGrib Ni 1
    ${tools_dir}/grib_ls -l 10,20,1 $tempGrib > $temp
    grep -q "Grid Point chosen #1 index=" $temp
done


# Reduced lat/lon with a single point at the poles
# ------------------------------------------------
cat > $tempFilt <<EOF
  set Nj = 5;
  set pl = {1, 4, 8, 4, 1};
  set numberOfDataPoints = 18;
  set numberOfValues = 18;
  set latitudeOfFirstGridPointInDegrees = 90;
  set latitudeOfLastGridPointInDegrees = -90;
  set longitudeOfFirstGridPointInDegrees = 0;
  set longitudeOfLastGridPointInDegrees = 359.5;
  set jDirectionIncrementInDegrees = 45;
  write;
EOF
${tools_dir}/grib_filter -o $tempGrib $tempFilt $ECCODES_SAMPLES_PATH/reduced_ll_sfc_grib2.tmpl
${tools_dir}/grib_ls -l 80,20,1 $tempGrib > $temp
grep -q "Grid Point chosen #3 index=0 " $temp
${tools_dir}/grib_ls -l -80,20,1 $tempGrib > $temp
grep -q "Grid Point chosen #1 index=17 " $temp


# Radius missing
sample2=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
${tools_dir}/grib_set -s shapeOfTheEarth=1 $sample2 $tempGrib
set +e
${tools_dir}/grib_get -l0,0 $tempGrib > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Key 'radius' is missing" $temp

# Repeated coordinates (zero increment): regular Gaussian, all longitudes equal
sample2=$ECCODES_SAMPLES_PATH/regular_gg_sfc_grib2.tmpl
${tools_dir}/grib_set -s longitudeOfFirstGridPoint=10000000,longitudeOfLastGridPoint=370000000,iScansNegatively=1 $sample2 $tempGrib
set +e
${tools_dir}/grib_ls -l 10,20 $tempGrib > $temp 2>&1
status=$?
set -e
if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
    [ $status -ne 0 ]
    grep -q "Grid has 64 distinct latitudes and 1 distinct longitudes" $temp
else
    # eckit::geo: a global grid, from 370 to 10 degrees
    [ $status -eq 0 ]
    grep -q "Grid Point chosen #1 index=3708 latitude=9.77 " $temp
fi

# Repeated coordinates (zero increment): regular lat/lon, all latitudes equal
sample2=$ECCODES_SAMPLES_PATH/regular_ll_sfc_grib2.tmpl
${tools_dir}/grib_set -s latitudeOfFirstGridPoint=10000000,latitudeOfLastGridPoint=10000000,jDirectionIncrement=0 $sample2 $tempGrib
set +e
${tools_dir}/grib_ls -l 10,20 $tempGrib > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ]
if [ $ECKIT_GEO_IN_USE -eq 0 ]; then
    grep -q "Grid has 1 distinct latitudes and 16 distinct longitudes" $temp
else
    grep -q "Wrong number of points" $temp
fi


# Reduced grids: number of grid points out-of-sync with the Data Section or the pl array
# ---------------------------------------------------------------------------------------
sample2=$ECCODES_SAMPLES_PATH/reduced_gg_pl_32_grib2.tmpl
grib_check_key_equals $sample2 numberOfDataPoints,numberOfValues "6114 6114"
for keys in numberOfValues=16 numberOfValues=7000 numberOfDataPoints=7000,numberOfValues=7000; do
    ${tools_dir}/grib_set -s $keys $sample2 $tempGrib
    set +e
    ${tools_dir}/grib_ls -l 0,0 $tempGrib > $temp 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    grep -q "Grid description is wrong or inconsistent" $temp
done

sample2=$ECCODES_SAMPLES_PATH/reduced_ll_sfc_grib2.tmpl
grib_check_key_equals $sample2 numberOfDataPoints,numberOfValues "313362 313362"
for keys in numberOfValues=16 numberOfValues=400000; do
    ${tools_dir}/grib_set -s $keys $sample2 $tempGrib
    set +e
    ${tools_dir}/grib_ls -l 0,0 $tempGrib > $temp 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    grep -q "Grid description is wrong or inconsistent" $temp
done
# Grid points outside the projection (their lat/lon are NaN, e.g. those of a space view which are
# not visible): they are not neighbours, the others are searched
# Only the first point lies inside the Lambert azimuthal disc of radius 2R
sample2=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
${tools_dir}/grib_set -s gridType=lambert_azimuthal_equal_area,Nx=4,Ny=1,numberOfDataPoints=4,numberOfValues=4,\
latitudeOfFirstGridPointInDegrees=0,longitudeOfFirstGridPointInDegrees=150,\
standardParallelInDegrees=0,centralLongitudeInDegrees=0,\
xDirectionGridLengthInMetres=2000000,yDirectionGridLengthInMetres=2000000 $sample2 $tempGrib
${tools_dir}/grib_ls -l 50,10 $tempGrib > $temp
grep -q "Grid Point chosen #1 index=0 latitude=0.00 longitude=150.00 " $temp
# Reduced lat/lon: huge Nj and no pl array
sample2=$ECCODES_SAMPLES_PATH/reduced_ll_sfc_grib2.tmpl
${tools_dir}/grib_set -s numberOfOctectsForNumberOfPoints=4,Nj=2147483648 $sample2 $tempGrib
set +e
${tools_dir}/grib_get -l0,0 $tempGrib > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Key/value not found" $temp


# Regular grid: invalid Ni/Nj (inconsistent with numberOfDataPoints, too large or zero)
sample2=$ECCODES_SAMPLES_PATH/regular_ll_sfc_grib2.tmpl
keyvals="Ni=17 Nj=0"
# These do not fit in a 32-bit long
[ $ECCODES_ON_WINDOWS -eq 1 ] || keyvals="$keyvals Ni=2147483648 Nj=2147483648 Ni=4294967294"
for keyval in $keyvals; do
    ${tools_dir}/grib_set -s $keyval $sample2 $tempGrib
    set +e
    ${tools_dir}/grib_ls -l 50,3 $tempGrib > $temp 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    grep -q "Grid description is wrong or inconsistent" $temp
done


# reduced Gaussian with an empty row inside the grid (its points moved to the next row)
# --------------------------------------------------------------------------------------
cat > $tempFilt <<EOF
  meta pl28 element(pl, 28);
  meta pl29 element(pl, 29);
  transient n28 = pl28;
  transient n29 = pl29;
  set pl28 = 0;
  set pl29 = n28 + n29;
  write;
EOF
${tools_dir}/grib_filter -o $tempGrib $tempFilt $ECCODES_SAMPLES_PATH/reduced_gg_pl_32_grib2.tmpl
set +e
${tools_dir}/grib_ls -l 10,20,1 $tempGrib > $temp 2>&1
status=$?
set -e
[ $status -ne 0 ]
# Rejected when the number of points is computed, or by the nearest search itself
grep -E -q "Invalid pl array|non-empty rows" $temp

# Nearest neighbours reused (same grid, same point) after an out-of-area error on another grid
# ---------------------------------------------------------------------------------------------
# grib_ls with a mask passes GRIB_NEAREST_SAME_GRID|GRIB_NEAREST_SAME_POINT for every message.
# Wide grid (the point is inside), then a 2x2 grid twice (the point is outside)
sample2=$ECCODES_SAMPLES_PATH/GRIB2.tmpl
cat > $tempFilt <<EOF
  set Ni = 2; set Nj = 2;
  set latitudeOfFirstGridPointInDegrees = 80; set latitudeOfLastGridPointInDegrees = 70;
  set longitudeOfLastGridPointInDegrees = 20;
  set iDirectionIncrementInDegrees = 20; set jDirectionIncrementInDegrees = 10;
  set values = { 1, 2, 3, 4 };
  write;
EOF
${tools_dir}/grib_filter -o $tempGrib $tempFilt $sample2
cat $sample2 $tempGrib $tempGrib > $tempRef
set +e
${tools_dir}/grib_ls -l 30,10,1,$sample2 $tempRef > $temp 2>&1
set -e
# The neighbours of the wide grid must not be used for the small one
grep -E -q "out of the grid area|out of range|Invalid index" $temp

# Reduced lat/lon: global grid and subarea in the same file, with a land-sea mask
# --------------------------------------------------------------------------------
# The subarea is done by the generic search. This must not change the results for the global grid
tempGribSub=temp.$label.sub.grib
sample2=$ECCODES_SAMPLES_PATH/reduced_ll_sfc_grib2.tmpl
${tools_dir}/grib_set -s longitudeOfLastGridPointInDegrees=180 $sample2 $tempGribSub
cat $sample2 $tempGribSub $sample2 > $tempGrib
${tools_dir}/grib_ls -l 40,20,4,$sample2 $sample2 | grep 'index=' > $tempRef
${tools_dir}/grib_ls -l 40,20,4,$sample2 $tempGrib | grep 'index=' > $temp
diff $tempRef $temp
grep -q "Grid Point chosen #1 index=54779 " $temp
rm -f $tempGribSub

# Clean up
rm -f $temp $tempRef $tempGrib $tempFilt
