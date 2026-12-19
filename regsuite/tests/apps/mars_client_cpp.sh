#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/mars-client-cpp
# REQUIRES: network flock
# The usage is replicated in apps/mars_client_cpp.cc (C API), the tools below.

. ./include
. ./apps/apps.inc

apps_run_cc mars_client_cpp


# ---------------------------------------------------------
# Test replicating the ecCodes tool usage of
# https://github.com/ecmwf/mars-client-cpp :
# - tests/bases/fdb/fdbbase_list_compact.sh.in:71-76
#     grib_set -s class=rd,expver=xxxx,type=fc,step=N
#   (setting MARS keys to build FDB test data; the listing then
#   selects/deduplicates messages by these keys, so the keys must
#   be readable back: replicated with grib_get -w / -p)
# - python/mars_client_testing/src/mars_client_testing/compare.py:10-11
#     COMPARATORS = { "bufr": "bufr_compare", "grib": "grib_compare -r" }
#   (regression-test pass/fail is decided by the exit status of the
#   comparator; -r makes the comparison order-insensitive because
#   mars-client output may reorder messages)
# - tests/compute/integration/mars-client-data.sh.in:44
#     grib_get_data -m missingValue <file>
#   (computed results are written to a text file and diff'ed against a
#   reference, so the output format and values must be stable)
# ---------------------------------------------------------

label="apps_mars_client_cpp_test"
tempGrib=temp.$label.grib
tempA=temp.$label.a.grib
tempB=temp.$label.b.grib
tempOut=temp.$label.out
tempRef=temp.$label.ref

input=${data_dir}/regular_latlon_surface.grib2

# --- fdbbase_list_compact.sh.in: grib_set of the MARS keys class/expver/type/step
# Each step value must be settable on its own copy and readable back
${tools_dir}/grib_set -s class=rd,expver=xxxx,type=fc,step=0 $input temp.$label.xxxx.0.grib
${tools_dir}/grib_set -s class=rd,expver=xxxx,type=fc,step=1 $input temp.$label.xxxx.1.grib
${tools_dir}/grib_set -s class=rd,expver=xxxx,type=fc,step=2 $input temp.$label.xxxx.2.grib
${tools_dir}/grib_set -s class=rd,expver=xxxy,type=fc,step=0 $input temp.$label.xxxy.0.grib

# The listing keys must be readable back exactly (grib_get -p, default string type)
val=$(${tools_dir}/grib_get -p class,expver,type,step temp.$label.xxxx.1.grib)
[ "$val" = "rd xxxx fc 1" ]

# A request selecting class=rd,expver=xxxx,type=fc must list steps 0 1 2
steps=$(${tools_dir}/grib_get -w class=rd,expver=xxxx,type=fc -p step \
    temp.$label.xxxx.0.grib temp.$label.xxxx.1.grib temp.$label.xxxx.2.grib | tr '\n' ' ')
[ "$steps" = "0 1 2 " ]

# expver=xxxy must not be selected by the expver=xxxx request (dedup depends on this)
set +e
${tools_dir}/grib_get -S -w class=rd,expver=xxxx -p step temp.$label.xxxy.0.grib > /dev/null
status=$?
set -e
[ $status -ne 0 ]

# --- compare.py: grib_compare -r, exit status 0 when the same messages are reordered
cat temp.$label.xxxx.0.grib temp.$label.xxxx.1.grib > $tempA
cat temp.$label.xxxx.1.grib temp.$label.xxxx.0.grib > $tempB
${tools_dir}/grib_compare -r $tempA $tempB > /dev/null

# ... and non-zero when a value differs (step=1 vs step=2)
set +e
${tools_dir}/grib_compare -r temp.$label.xxxx.1.grib temp.$label.xxxx.2.grib > /dev/null 2>&1
status=$?
set -e
[ $status -ne 0 ]

# --- compare.py: bufr_compare exit status on identical vs different BUFR files
cp ${data_dir}/bufr/aaen_55.bufr $tempA
cp ${data_dir}/bufr/aaen_55.bufr $tempB
${tools_dir}/bufr_compare $tempA $tempB > /dev/null

set +e
${tools_dir}/bufr_compare ${data_dir}/bufr/aaen_55.bufr ${data_dir}/bufr/aben_55.bufr > /dev/null 2>&1
status=$?
set -e
[ $status -ne 0 ]

# --- mars-client-data.sh.in: grib_get_data -m missingValue and a diff against a
# reference; the header line and the number of data lines must be stable
${tools_dir}/grib_get_data -m missingValue temp.$label.xxxx.0.grib > $tempOut
${tools_dir}/grib_get_data -m missingValue temp.$label.xxxx.0.grib > $tempRef
diff $tempOut $tempRef

# output is "Latitude Longitude Value" + one line per data point (496 here)
head=$(head -1 $tempOut)
[ "$head" = "Latitude Longitude Value" ]
count=$(tail -n +2 $tempOut | wc -l)
n_points=$(${tools_dir}/grib_get -p numberOfDataPoints temp.$label.xxxx.0.grib)
[ "$count" = "$n_points" ]
[ "$count" = "496" ]

rm -f temp.$label.*
