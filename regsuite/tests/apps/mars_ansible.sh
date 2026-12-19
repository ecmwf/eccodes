#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/mars-ansible
# REQUIRES: network flock
# The usage is replicated in the tools below.

. ./include
. ./apps/apps.inc

# ---------------------------------------------------------
# Repository: https://github.com/ecmwf/mars-ansible
# Replicates:
#   - tools/fdbtest_retrieve_mod_upload.sh:78-79:
#       grib_set -s expver=0005 ${zmars}'_'${targetfile}  0005.grib
#       grib_set -s expver=4407 ${zmars}'_'${targetfile}  4407.grib
#     changing the experiment version of retrieved fields before writing
#     them to FDB (grib2fdb), keeping the 4-character expver encoding.
#   - tools/fdbtest_retrieve_mod_upload.sh:80: cat 0005.grib 4407.grib > zzz.grib
#     (concatenating messages; each message keeps its own expver).
# Aspects of ecCodes: grib_set -s expver=NNNN on GRIB2 messages, and reading
#   the expver back per message with grib_get (one output line per message).
# ---------------------------------------------------------


label="apps_mars_ansible_test"
tempIn=temp.${label}.in.grib
temp0005=temp.${label}.0005.grib
temp4407=temp.${label}.4407.grib
tempZzz=temp.${label}.zzz.grib
tempGet=temp.${label}.get.txt
tempRef=temp.${label}.ref.txt

input=${data_dir}/regular_latlon_surface.grib2
cp $input $tempIn

# fdbtest_retrieve_mod_upload.sh:78-79: rewrite expver to two experiment versions
${tools_dir}/grib_set -s expver=0005 $tempIn $temp0005
${tools_dir}/grib_set -s expver=4407 $tempIn $temp4407

# check each file carries the requested expver (as fdb/mars would index it)
${tools_dir}/grib_get -p expver $temp0005 > $tempGet
cat > $tempRef <<EOF
0005
EOF
diff $tempRef $tempGet

${tools_dir}/grib_get -p expver $temp4407 > $tempGet
cat > $tempRef <<EOF
4407
EOF
diff $tempRef $tempGet

# line 80: concatenate both experiments into one file for a single grib2fdb call
cat $temp0005 $temp4407 > $tempZzz
${tools_dir}/grib_get -p expver $tempZzz > $tempGet
cat > $tempRef <<EOF
0005
4407
EOF
diff $tempRef $tempGet

rm -f $tempIn $temp0005 $temp4407 $tempZzz $tempGet $tempRef
