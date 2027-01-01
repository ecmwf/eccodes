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

# Second order packing: the grouping of the values must give small messages, and keep the values

label="grib_second_order_grouping_test"
tempFilter=temp.$label.filter
tempSimple=temp.$label.simple.grib
tempSecond=temp.$label.second.grib
sample=$ECCODES_SAMPLES_PATH/regular_ll_sfc_grib2.tmpl

# Arguments: name of the field, number of points along a parallel and a meridian, largest size of the message (bytes)
check_field()
{
    field=$1; ni=$2; nj=$3; max_size=$4

    awk -v F=$field -v NI=$ni -v NJ=$nj 'BEGIN {
        printf "set Ni = %d; set Nj = %d; set bitsPerValue = 16;\n", NI, NJ
        printf "set values = {"
        for (i = 0; i < NI * NJ; i++) {
            if (F == "constant") # zero, but for a few values
                v = (i >= 3000 && i < 3100) ? (i * 7919) % 101 : 0
            else                 # smooth field with noisy areas
                v = int(2000 * (1 + sin(i / 300))) + ((int(i / 50) % 4) ? 0 : (i * 7919) % 211)
            printf "%s%d", (i ? "," : ""), v
        }
        printf "};\n"
        printf "set changeDecimalPrecision = 0;\n"
        printf "write;\n"
    }' > $tempFilter
    ${tools_dir}/grib_filter -o $tempSimple $tempFilter $sample
    grib_check_key_equals $tempSimple packingType,decimalScaleFactor,binaryScaleFactor "grid_simple 0 0"

    for packing in grid_second_order grid_second_order_no_SPD grid_second_order_SPD1 grid_second_order_SPD3; do
        ${tools_dir}/grib_set -r -s packingType=$packing $tempSimple $tempSecond
        # The same values (no tolerance)
        ${tools_dir}/grib_compare -c values $tempSimple $tempSecond
        if [ $packing = grid_second_order ]; then
            size=$(${tools_dir}/grib_get -p totalLength $tempSecond)
            echo "$field: $size bytes (max=$max_size)"
            [ $size -le $max_size ]
        fi
    done
}

check_field constant 600 600 400
check_field noise 200 200 20700
# Less values than in a block or a group
check_field noise 5 1 300
check_field noise 7 3 300

rm -f $tempFilter $tempSimple $tempSecond
