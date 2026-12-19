#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/webdev
# REQUIRES: network flock
# The usage is replicated in apps/webdev.cc (C API), the tools below.

. ./include
. ./apps/apps.inc

apps_run_cc webdev

# ---------------------------------------------------------------------------
# Repository: webdev (https://github.com/ecmwf/webdev)
#
# Replicates the ecCodes tool usage of the services:
#
# - services/make_geopoint/make_geopoint.py and services/probe/probe.py:
#     script = "grib_ls -m -j -l %s,%s,4 %s" (lat, lon rounded to 0-360):
#     JSON output with the mars keys (-m) and the 4 nearest neighbours; the
#     services json.loads() the stdout and use n["neighbours"][i]["value"].
# - services/macros/test_sort_fields.py:
#     broker.execute("grib_ls", data, ["-m", "-P", "min:i,max:i,avg:i", "-j"])
#     -> the JSON statistics keys must be present for the field sorting.
# - services/eccodes_cmd/eccodes_cmd.py: grib_ls <options> <file> with JSON
#     output parsed by the service ("results": json.loads(self.data)).
# - services/bufr_checker/bufr_checker.py:
#     bufr_get -V (version string stored in the answer),
#     bufr_count <file> (parsed as the number of messages),
#     bufr_dump -w count=1 -ja <file> (must exit 0 and print JSON, which the
#     service wraps into jsonCallback(...) for the browser).
# - services/metview/macros/percentile_grib.py extract_field():
#     grib_copy -w count=<n> <input> <output>  (pick the n-th field of the
#     sorted ensemble distribution).
# - opsview/apps_plugins/services/api_checks/protocol_checks.py:
#     grib_compare <reference> <target> for download verification.
# ---------------------------------------------------------------------------


label="apps_webdev_test"
tempOut=temp.${label}.out
tempGrib=temp.${label}.grib
tempGrib2=temp.${label}2.grib

input=${data_dir}/regular_latlon_surface.grib1

# ---- grib_ls -m -j -l lat,lon,4 (make_geopoint.py / probe.py) ----
# The longitude passed by the app is normalised with float(lon) % 360.0.
${tools_dir}/grib_ls -m -j -l 40,5,4 $input > $tempOut
# probe.py: json.loads(self.data) yields the list of neighbour results
grep -q '"neighbours"' $tempOut
grep -q '"selected"' $tempOut
[ "$(grep -c '"index"' $tempOut)" -eq 4 ]
# the neighbours carry the value and the unit used by the geopoint answer
grep -q '"value"' $tempOut
grep -q '"unit" : "K"' $tempOut

# ---- grib_ls -m -P min:i,max:i,avg:i -j (macros/test_sort_fields.py) ----
${tools_dir}/grib_ls -m -P min:i,max:i,avg:i -j $input > $tempOut
grep -q '"min"' $tempOut
grep -q '"max"' $tempOut
grep -q '"avg"' $tempOut

# ---- eccodes_cmd.py: plain grib_ls with -p and JSON output ----
${tools_dir}/grib_ls -p shortName,levelist,param -j $input > $tempOut
# levelist is not_found on a surface field; grib_ls still exits 0
grep -q '"shortName"' $tempOut
grep -q '2t' $tempOut

# ---- bufr_checker.py ----
${tools_dir}/bufr_get -V > $tempOut
grep -q "ecCodes" $tempOut
${tools_dir}/bufr_count ${data_dir}/bufr/aaen_55.bufr > $tempOut
# check_output(...) is logged by the service; it must be the message count
grep -q '^1$' $tempOut
${tools_dir}/bufr_dump -w count=1 -ja ${data_dir}/bufr/aaen_55.bufr > $tempOut
# returncode 0 and stdout parsed with bleach/json as a JSON document
grep -q '"messages"' $tempOut

# ---- percentile_grib.py: grib_copy -w count=<th> ----
cat $input $input $input > $tempGrib
${tools_dir}/grib_copy -w count=2 $tempGrib $tempGrib2
[ "$(${tools_dir}/grib_count $tempGrib2)" -eq 1 ]

# ---- opsview api_checks: grib_compare reference target ----
${tools_dir}/grib_compare $input $tempGrib2
# a different field must not compare equal: the check reports a failure
set +e
${tools_dir}/grib_set -s level=500 $tempGrib2 $tempGrib > /dev/null 2>&1
${tools_dir}/grib_compare $tempGrib2 $tempGrib > /dev/null 2>&1
status=$?
set -e
[ $status -ne 0 ]

# Clean up
rm -f $tempOut $tempGrib $tempGrib2
