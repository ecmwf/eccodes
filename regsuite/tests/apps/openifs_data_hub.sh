#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/openifs-data-hub
# REQUIRES: network flock
# The usage is replicated in the tools below.

. ./include
. ./apps/apps.inc

# ---------------------------------------------------------
# Repository: https://github.com/ecmwf/openifs-data-hub
# Replicates:
#   - ecf/pproc.ecf:233-234:
#       startdate=$(grib_get -p dataDate -w shortName=lnsp ICMSH*)
#       dummy=$(grib_get -p dataTime -w shortName=lnsp ICMSH*)
#     reading the start date/time of the spectral file via a
#     "grib_get -p <keys> -w <where-clause>" on shortName=lnsp.
#   - ecf/tests/kgo-harness/scripts/compare-kgo.py:57-60 (GRIB_SKIP_KEYS_DEFAULT:
#     experimentVersionNumber, marsExpver, generatingProcessIdentifier) and
#     compare-kgo.py:197-205: grib_compare with the skip list passed as
#     -b <comma-separated keys>; return code 0 = KGO matched, != 0 = difference.
# Aspects of ecCodes: grib_get with a where clause on shortName, grib_compare
#   -b key blacklisting (identical files match, files differing only in
#   blacklisted keys still match, files differing in other keys do not).
# ---------------------------------------------------------


label="apps_openifs_data_hub_test"
tempLnsp=temp.${label}.lnsp.grib
tempGet=temp.${label}.get.txt
tempKgo=temp.${label}.kgo.grib
tempTest=temp.${label}.test.grib
tempDiff=temp.${label}.diff.grib

# lnsp field as in pproc.ecf (ICMSH* contains lnsp); build one from the data file
${tools_dir}/grib_set -s paramId=152 ${data_dir}/regular_latlon_surface.grib2 $tempLnsp

# pproc.ecf:233-234: read startdate and time from the lnsp field
startdate=$(${tools_dir}/grib_get -p dataDate -w shortName=lnsp $tempLnsp)
dummy=$(${tools_dir}/grib_get -p dataTime -w shortName=lnsp $tempLnsp)
case $startdate in
    [0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9]) ;;
    *) echo "apps_openifs_data_hub: bad startdate '$startdate'"; exit 1;;
esac
case $dummy in
    [0-9][0-9][0-9][0-9]) ;;
    *) echo "apps_openifs_data_hub: bad dataTime '$dummy'"; exit 1;;
esac

# compare-kgo.py: two GRIB files of the same request must compare equal
${tools_dir}/grib_set -s "generatingProcessIdentifier=11,experimentVersionNumber=1" ${data_dir}/regular_latlon_surface.grib2 $tempKgo
${tools_dir}/grib_set -s "generatingProcessIdentifier=11,experimentVersionNumber=1" ${data_dir}/regular_latlon_surface.grib2 $tempTest

# identical files: grib_compare without and with the -b skip list -> rc 0
${tools_dir}/grib_compare $tempKgo $tempTest
${tools_dir}/grib_compare -b experimentVersionNumber,marsExpver,generatingProcessIdentifier $tempKgo $tempTest

# files differing only in the blacklisted keys must still match (compare-kgo.py)
${tools_dir}/grib_set -s "generatingProcessIdentifier=22,experimentVersionNumber=2" ${data_dir}/regular_latlon_surface.grib2 $tempDiff
${tools_dir}/grib_compare -b experimentVersionNumber,marsExpver,generatingProcessIdentifier $tempKgo $tempDiff

# a real difference must be reported (rc != 0), as compare-kgo.py expects
set +e
${tools_dir}/grib_compare -b experimentVersionNumber,marsExpver,generatingProcessIdentifier $tempKgo $tempLnsp > /dev/null 2>&1
status=$?
set -e
[ $status -ne 0 ]

rm -f $tempLnsp $tempGet $tempKgo $tempTest $tempDiff
