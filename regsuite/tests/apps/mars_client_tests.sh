#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/mars-client-tests
# REQUIRES: network flock
# The usage is replicated in the tools below.

. ./include
. ./apps/apps.inc

# ---------------------------------------------------------------
# Application: mars-client-tests (https://github.com/ecmwf/mars-client-tests)
# Replicated ecCodes usage (tools only):
#   - src/mars_client_testing/util/compare.py: COMPARATORS maps FileType.GRIB
#     (magic b"GRIB" in the first bytes) to the command "grib_compare -r" and
#     FileType.BUFR (magic b"BUFR") to "bufr_compare"; FileType detection reads
#     the first bytes of the file.
#   - src/mars_client_testing/cli/common.py: GRIB_REPACK = "grib_copy -r
#     {source} {target}" used as the repack step of the compare chain
#     ("A file that grib_copy cannot read ends the chain").
#   - scenarios/client_tests/accuracy.sh: grib_get -pbitsPerValue <file>
#   - scenarios/client_tests/L137.sh: grib_set -seditionNumber=1 <in> <out>
#   - scenarios/client_tests/sfc.sh (comment): known-issue workaround
#     "grib_compare -cvalues -A1.0e-20 ..."
# Depends on: grib_compare (-r, -c, -A), bufr_compare, grib_copy -r,
#             grib_get -p, grib_set -s, GRIB/BUFR file magic.
# ---------------------------------------------------------------


label="apps_mars_client_tests_test"
tempGrb=temp.${label}.grib1
tempGrbCopy=temp.${label}.copy.grib1
tempGrbRepack=temp.${label}.repack.grib1
tempGrbEd1=temp.${label}.ed1.grib1
tempBufr=temp.${label}.bufr
tempBufrCopy=temp.${label}.copy.bufr

# Input as MARS delivers it: GRIB edition 1 lat/lon surface field
${tools_dir}/grib_set -s shortName=2t ${samp_dir}/regular_ll_sfc_grib1.tmpl $tempGrb

# compare.py filetype(): first bytes of a GRIB file are the magic "GRIB"
magicGrb=$(head -c 4 $tempGrb)
[ "$magicGrb" = "GRIB" ] || exit 1

# compare.py COMPARATORS[GRIB] = "grib_compare -r"; two identical files compare equal
cp $tempGrb $tempGrbCopy
${tools_dir}/grib_compare -r $tempGrb $tempGrbCopy

# cli/common.py compare chain: repack the new file with "grib_copy -r" and make
# sure the repacked file is still readable by the tools
${tools_dir}/grib_copy -r $tempGrb $tempGrbRepack
[ "$(${tools_dir}/grib_get -pedition $tempGrbRepack)" = "1" ]

# scenarios/client_tests/accuracy.sh: grib_get -pbitsPerValue prints a number
bpv=$(${tools_dir}/grib_get -pbitsPerValue $tempGrb)
echo "$bpv" | grep -Eq '^[0-9]+$'

# scenarios/client_tests/L137.sh: grib_set -seditionNumber=1 converts to GRIB 1
${tools_dir}/grib_set -seditionNumber=1 $tempGrb $tempGrbEd1
[ "$(${tools_dir}/grib_get -pedition $tempGrbEd1)" = "1" ]

# scenarios/client_tests/sfc.sh known-issue workaround: compare only values
# with an absolute tolerance of 1.0e-20
${tools_dir}/grib_compare -cvalues -A1.0e-20 $tempGrb $tempGrbCopy

# compare.py: BUFR files (magic "BUFR") are compared with bufr_compare
cp ${data_dir}/bufr/PraticaTemp.bufr $tempBufr
cp $tempBufr $tempBufrCopy
magicBufr=$(head -c 4 $tempBufr)
[ "$magicBufr" = "BUFR" ] || exit 1
${tools_dir}/bufr_compare $tempBufr $tempBufrCopy

rm -f $tempGrb $tempGrbCopy $tempGrbRepack $tempGrbEd1 $tempBufr $tempBufrCopy
