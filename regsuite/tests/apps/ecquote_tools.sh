#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/ecquote-tools
# REQUIRES: network flock
# The usage is replicated in apps/ecquote_tools.cc (C API), the tools below.

. ./include
. ./apps/apps.inc

apps_run_cc ecquote_tools

# ---------------------------------------------------------------------------
# Repository: ecquote-tools (https://github.com/ecmwf/ecquote-tools)
#
# Replicates the ecCodes tool usage of the resource generation scripts:
#
# - scripts/grib-size.sh:
#     grib_set -s edition=2 tmp.grib <name>.grib
#     grib_get -p edition,totalLength <name>.grib
#     grib_dump -D <name>.grib | egrep section.Length | sed 's/.*section/section/'
#   (the section sizes are then compared against the ecquote cost model, so the
#   exact per-section lengths of the edition-2 conversion are load bearing).
# - scripts/create-postproc-txt.sh:
#     export ECCODES_GRIB_LARGE_CONSTANT_FIELDS=1   ("No zero value fields")
#     date=$(grib_get -p date $input)
#   and the constant-field re-encode that the env var controls: with
#   ECCODES_GRIB_LARGE_CONSTANT_FIELDS=1 a constant field is packed with
#   bitsPerValue=16 instead of being written as a zero-bit constant field.
# ---------------------------------------------------------------------------


label="apps_ecquote_tools_test"
tempGrib=temp.${label}.grib
tempOut=temp.${label}.out
tempRef=temp.${label}.ref

# ---- grib-size.sh: convert a MARS-style GRIB1 field to edition 2 ----
${tools_dir}/grib_set -s edition=2 ${data_dir}/regular_latlon_surface.grib1 $tempGrib

# grib_get -p edition,totalLength $m.grib
cat > $tempRef <<'EOF'
2 1188
EOF
${tools_dir}/grib_get -p edition,totalLength $tempGrib > $tempOut
diff -w $tempRef $tempOut

# grib_dump -D $m.grib | egrep section.Length | sed 's/.*section/section/'
# (these are the section sizes the ecquote model must predict)
cat > $tempRef <<'EOF'
section0Length = 16 (read-only)
section1Length = 21 (read-only)
section2Length = 17 (read-only)
section3Length = 72 (read-only)
section4Length = 34 (read-only)
section5Length = 21 (read-only)
section6Length = 6 (read-only)
section7Length = 997 (read-only)
section8Length = 4 (read-only)
EOF
${tools_dir}/grib_dump -D $tempGrib | grep -E 'section.Length' | sed 's/.*section/section/' > $tempOut
diff $tempRef $tempOut

# ---- create-postproc-txt.sh: grib_get -p date on the MARS input field ----
date=$(${tools_dir}/grib_get -p date ${data_dir}/regular_latlon_surface.grib1)
[ "$date" = "20080206" ]

# ---- ECCODES_GRIB_LARGE_CONSTANT_FIELDS=1 while the fields are produced ----
# The script exports the variable and then generates constant-value fields;
# re-encoding the sample with all values set (-d1) shows the packing choice:
# with the variable set the constant field keeps 16 bits per value,
# without it the field collapses to a zero-bit constant field.
env ECCODES_GRIB_LARGE_CONSTANT_FIELDS=0 ${tools_dir}/grib_set -d1 ${data_dir}/sample.grib2 $tempGrib
cat > $tempRef <<'EOF'
1 0 5
EOF
${tools_dir}/grib_get -p const,bitsPerValue,section7Length $tempGrib > $tempOut
diff -w $tempRef $tempOut

env ECCODES_GRIB_LARGE_CONSTANT_FIELDS=1 ${tools_dir}/grib_set -d1 ${data_dir}/sample.grib2 $tempGrib
cat > $tempRef <<'EOF'
1 16 997
EOF
${tools_dir}/grib_get -p const,bitsPerValue,section7Length $tempGrib > $tempOut
diff -w $tempRef $tempOut

# Clean up
rm -f $tempGrib $tempOut $tempRef
