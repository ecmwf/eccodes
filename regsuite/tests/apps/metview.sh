#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/metview
# REQUIRES: network flock
# The usage is replicated in apps/metview.cc (C API), the tools below.

. ./include
. ./apps/apps.inc

apps_run_cc metview


label="apps_metview_test"

gfile=${data_dir}/regular_latlon_surface.grib2

# --- scripts/mv_flextra_prep: validityDate/validityTime of the first message ---
tempGrb=temp.${label}.grb
tempTxt=temp.${label}.txt
${tools_dir}/grib_get -p validityDate -w count=1 ${gfile} > ${tempTxt}
cat ${tempTxt}
grep -q 20080206 ${tempTxt}
${tools_dir}/grib_get -p validityTime -w count=1 ${gfile} | awk '{printf("%04d", $1)}' > ${tempTxt}
cat ${tempTxt}; echo
grep -q '^1200$' ${tempTxt}
rm -f ${tempTxt}

# --- scripts/mv_grib_dump: extract the first message, then grib_dump -O ---
# single-message file: offset 1, length = whole file; the script pipes tail|head
tempDump=temp.${label}.dump
head -c 1188 ${gfile} > ${tempGrb}
${tools_dir}/grib_dump -O ${tempGrb} > ${tempDump}
grep -q 'identifier = GRIB' ${tempDump}
grep -q 'editionNumber = 2' ${tempDump}
grep -q 'Ni = 16' ${tempDump}
rm -f ${tempGrb} ${tempDump}

# --- failure case: mv_grib_dump on a truncated file must fail with an error ---
set +e
head -c 100 ${gfile} > ${tempGrb}
${tools_dir}/grib_dump -O ${tempGrb} > ${tempDump} 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -qE 'ERROR|error' ${tempDump}
rm -f ${tempGrb} ${tempDump}
