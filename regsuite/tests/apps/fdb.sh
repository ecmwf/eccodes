#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/fdb
# REQUIRES: network flock
# The usage is replicated in apps/fdb.cc (C API), the tools below.

. ./include
. ./apps/apps.inc

apps_run_cc fdb

# ---------------------------------------------------------------------
# Replicates the ecCodes *tool* usage of the ecmwf/fdb test suite:
#  - tests/fdb/tools/wipe/wipe.sh.in:
#      grib_set -s class=rd,expver=xxxx,type=fc,step=0 "$src_data" data.xxxx.0.grib
#      grib_set -s class=rd,expver=xxxx,type=fc,step=1 "$src_data" data.xxxx.1.grib
#      grib_set -s class=rd,expver=xxxy,type=fc,step=0 "$src_data" data.xxxy.0.grib
#    fdb test data is prepared by rewriting the MARS keys of a GRIB message
#    with grib_set before archiving it with fdb-write.
#  - tests/fdb_e2e/tool_tests/subtocs/write/simple.sh:
#      grib_ls -m data.xxxx.0.grib
#    grib_ls -m prints the MARS keys as a column table; the fdb suite parses
#    such listings (FDB-291 greps fdb-list output for
#    "{class=rd,expver=xxxx,...,step=0,...}"). Here the table is unfolded into
#    key=value form and checked with grep, replicating those key checks.
#
# Depends on: grib_set rewriting the ECMWF/MARS keys (class, expver, type,
# step) in place, and grib_ls -m listing them. The template is an ECMWF GRIB
# carrying the local section (as fdb's own template files), so that
# class/expver/type are settable.
# ---------------------------------------------------------------------


label="apps_fdb_test"
tempOut=temp.${label}.out
tempKv=temp.${label}.kv
temp1=temp.${label}.xxxx.0.grib
temp2=temp.${label}.xxxx.1.grib
temp3=temp.${label}.xxxy.0.grib

src=${data_dir}/reduced_gaussian_pressure_level.grib2

# Unfold a grib_ls column listing (line 1: file name, line 2: keys,
# line 3: values) into key=value form
unfold() {
    awk 'NR==2 { for (i = 1; i <= NF; i++) h[i] = $i; next }
         NR==3 { for (i = 1; i <= NF; i++) print h[i] "=" $i }' "$1" > $tempKv
}

# grib_set rewriting of MARS keys, exactly as fdb's wipe tool test does
${tools_dir}/grib_set -s class=rd,expver=xxxx,type=fc,step=0 $src $temp1
${tools_dir}/grib_set -s class=rd,expver=xxxx,type=fc,step=1 $src $temp2
${tools_dir}/grib_set -s class=rd,expver=xxxy,type=fc,step=0 $src $temp3

# grib_ls -m: the MARS-key listing used by the fdb tool tests
${tools_dir}/grib_ls -m $temp1 > $tempOut
unfold $tempOut

# the rewritten keys must be listed with their new values (wipe.sh.in)
grep -q "class=rd" $tempKv || exit 1
grep -q "expver=xxxx" $tempKv || exit 1
grep -q "type=fc" $tempKv || exit 1
grep -q "step=0" $tempKv || exit 1
# keys not touched by grib_set must survive unchanged
grep -q "levtype=pl" $tempKv || exit 1
grep -q "stream=oper" $tempKv || exit 1
grep -q "domain=g" $tempKv || exit 1

# the other data variants of wipe.sh.in: expver=xxxy and step=1
${tools_dir}/grib_ls -m $temp3 > $tempOut
unfold $tempOut
grep -q "expver=xxxy" $tempKv || exit 1
grep -q "step=0" $tempKv || exit 1

${tools_dir}/grib_ls -m $temp2 > $tempOut
unfold $tempOut
grep -q "expver=xxxx" $tempKv || exit 1
grep -q "step=1" $tempKv || exit 1
if grep -q "expver=xxxy" $tempKv; then exit 1; fi

rm -f $tempOut $tempKv $temp1 $temp2 $temp3
