#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/prepml
# REQUIRES: network flock
# The usage is replicated in the tools below.

. ./include
. ./apps/apps.inc

# ---------------------------------------------------------
# Repository: https://github.com/ecmwf/prepml
# Replicates:
#   - tools/grib-templates.py:141-150: for each template GRIB retrieved from
#     MARS ("params that come in grib1 from mars will be converted to grib2"):
#       extra = ["-s", "edition=2,tablesVersion=32"]   # tablesVersion needed to
#                   avoid the MTG2Switch (which brings timespan)
#       grib_set -d 0 -s edition=2,tablesVersion=32 <target>.temp <target>
#     i.e. convert GRIB1 to GRIB2 with a fixed tablesVersion and set all
#     data values to the constant 0 (the template values are zeroed).
# Aspects of ecCodes: grib_set -d <value> (constant field), GRIB1->GRIB2
#   conversion by setting edition=2, setting tablesVersion, and the result
#   being readable as GRIB2 with the values intact.
# ---------------------------------------------------------


label="apps_prepml_test"
tempIn=temp.${label}.in.grib
tempOut=temp.${label}.out.grib
tempGet=temp.${label}.get.txt
tempRef=temp.${label}.ref.txt

input=${data_dir}/regular_latlon_surface.grib1

# grib-templates.py: the snowc case: a GRIB1 field converted to GRIB2
cp $input $tempIn

# grib-templates.py:149: grib_set -d 0 -s edition=2,tablesVersion=32
${tools_dir}/grib_set -d 0 -s edition=2,tablesVersion=32 $tempIn $tempOut

# the template must now be GRIB2 with the requested tablesVersion
${tools_dir}/grib_get -p edition,tablesVersion $tempOut > $tempGet
cat > $tempRef <<EOF
2 32
EOF
diff $tempRef $tempGet

# and all values must be the constant 0 set by -d 0
${tools_dir}/grib_get_data $tempOut > $tempGet
if grep -E 'e[+-][0-9]+$' $tempGet | grep -q -v '0\.0000000000e+00'; then
    echo "apps_prepml: non-zero values after 'grib_set -d 0'"
    cat $tempGet
    exit 1
fi

rm -f $tempIn $tempOut $tempGet $tempRef
