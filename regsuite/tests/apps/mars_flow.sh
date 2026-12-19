#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/mars-flow
# REQUIRES: network flock
# The usage is replicated in the tools below.

. ./include
. ./apps/apps.inc

# ---------------------------------------------------------------
# Application: mars-flow (https://github.com/ecmwf/mars-flow)
# Replicated ecCodes usage (tools only), from tests/mars_client/:
#   - retrieve/accuracy.sh:8  "grib_get -pbitsPerValue $1"
#   - retrieve/custom.sh:56   "grib_compare test.grib oper.grib"
#   - retrieve/wave.sh:9      COMPARE="grib_compare -boctetAtWichPackedDataBegins "
#   - retrieve/L137.sh:36     grib_set -seditionNumber=1 $f ${f}.grib1
#                             (expected to fail for the GRIB-262 field; here the
#                              plain lat/lon conversion which must succeed)
#   - mars_client/grib2fdb5.sh:29 "grib_set -smars.expver:s=$expver ..."
# Depends on: grib_get -p, grib_compare (-b <key>), grib_set -s on
#             mars.expver (mars namespace) and editionNumber (edition change).
#   - mars_client/retrieve/issame.sh:9, compute.sh:13 "grib_get -pgridName 2t": the name of
#     the grid of an operational analysis (reduced Gaussian)
# ---------------------------------------------------------------


label="apps_mars_flow_test"
tempGrb=temp.${label}.grib1
tempGrbCopy=temp.${label}.copy.grib1
tempExpver=temp.${label}.expver.grib1
tempEd1=temp.${label}.ed1.grib1

# Input as MARS delivers it: GRIB edition 1 lat/lon surface field
${tools_dir}/grib_set -s shortName=2t ${samp_dir}/regular_ll_sfc_grib1.tmpl $tempGrb
cp $tempGrb $tempGrbCopy

# accuracy.sh: grib_get -pbitsPerValue prints a number
bpv=$(${tools_dir}/grib_get -pbitsPerValue $tempGrb)
echo "$bpv" | grep -Eq '^[0-9]+$'

# custom.sh: plain grib_compare of two identical files succeeds
${tools_dir}/grib_compare $tempGrb $tempGrbCopy

# wave.sh: grib_compare restricted to the key octetAtWichPackedDataBegins
${tools_dir}/grib_compare -boctetAtWichPackedDataBegins $tempGrb $tempGrbCopy

# grib2fdb5.sh: set the mars namespace key mars.expver on the target
${tools_dir}/grib_set -smars.expver:s=0001 $tempGrb $tempExpver
[ "$(${tools_dir}/grib_get -p mars.expver $tempExpver)" = "0001" ]

# L137.sh: edition change with grib_set -seditionNumber=1 (succeeds for lat/lon)
${tools_dir}/grib_set -seditionNumber=1 $tempGrb $tempEd1
[ "$(${tools_dir}/grib_get -pedition $tempEd1)" = "1" ]

# issame.sh: the grid of the retrieved operational field
[ "$(${tools_dir}/grib_get -pgridName ${samp_dir}/reduced_gg_pl_1280_grib2.tmpl)" = "N1280" ]

rm -f $tempGrb $tempGrbCopy $tempExpver $tempEd1
