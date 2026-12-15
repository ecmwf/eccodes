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

label="grib_octahedral_test"
temp=temp.$label.txt

# All our current GRIB samples (with reduced gaussian grids) are NON-Octahedral
for s in $ECCODES_SAMPLES_PATH/reduced_gg_pl*.tmpl; do
    grib_check_key_equals $s "isOctahedral" "0"
done

# Check an actual global Octahedral
input=${data_dir}/msl.octa.glob.grib1
grib_check_key_equals $input "global,isOctahedral" "1 1"

# Check numberOfDataPoints
grib_check_key_equals $input "numberOfDataPoints,numberOfCodedValues" "6599680 6599680"

# Only do lengthy iterator test if extra tests are enabled
if [ $HAVE_EXTRA_TESTS -eq 1 -a $HAVE_GEOGRAPHY -eq 1 ]; then
    ${tools_dir}/grib_get_data $input > $temp
    numlines=`wc -l $temp | awk '{print $1}'`
    [ "$numlines" = "6599681" ]     # 1 + numberOfDataPoints
fi

# Regular Gaussian (no pl array)
input=${data_dir}/regular_gaussian_model_level.grib2
grib_check_key_equals $input isOctahedral 0

result=$( $tools_dir/grib_get -s Ni=missing -p isOctahedral $input )
[ $result -eq 0 ]

# Reduced Gaussian with an empty pl array (Nj=0)
for s in reduced_gg_pl_32_grib1.tmpl reduced_gg_pl_32_grib2.tmpl; do
    for key in global isOctahedral gridName; do
        set +e
        ${tools_dir}/grib_get -s Nj=0 -p $key $ECCODES_SAMPLES_PATH/$s > $temp 2>&1
        status=$?
        set -e
        [ $status -ne 0 ]
        grep -q "pl array cannot be empty" $temp
    done
done

# Clean up
rm -f $temp
