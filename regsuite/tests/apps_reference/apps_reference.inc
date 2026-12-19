#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# Test body, run in parts by the scripts part*.sh in this directory.
#
# The behaviour of ecCodes on the GRIB and BUFR files of the ECMWF applications: the files of the
# repositories of https://github.com/ecmwf (test data, templates, samples) are in
# $data_dir/APPS/<repository>/<path>. apps_capture prints, for every message, the keys the
# applications read, hashes of the decoded values and coordinates, the messages ecCodes encodes
# from it (clone, repacking, other bits per value, other edition, CCSDS), and the behaviour on
# truncated messages; $ref_dir/APPS/<repository>/<path>.txt is the reference. Any difference,
# also a single bit of a value or of an encoded message, fails the test.
#
# After an intended change, write the references again with ECCODES_REGSUITE_APPS_UPDATE=1.

. ./include

# The references are for x86_64: elsewhere the last bits of the coordinates can differ
[ "$(uname -m)" = x86_64 ] || regsuite_skip "the references are for x86_64"

my_data=$data_dir/APPS
my_ref=$ref_dir/APPS

cd $TMPDIR
$CXX -std=c++17 -O2 $ECCODES_CFLAGS -DECCODES_APPS_HAVE_AEC=$HAVE_AEC ${ASAN_COMPILE_FLAGS:-} \
    $test_dir/apps_reference/apps_capture.cc $ECCODES_LIBS -o apps_capture

files=$(cd $my_data && find . -type f ! -name SOURCES.tsv ! -name README.md | sort)
failed=0
for f in $(regsuite_part $files); do
    if ! ./apps_capture $my_data/$f > capture.txt 2> /dev/null; then
        echo "FAILED: apps_capture $f"
        failed=$((failed + 1))
    elif [ -n "${ECCODES_REGSUITE_APPS_UPDATE:-}" ]; then
        mkdir -p $(dirname $my_ref/$f)
        cp capture.txt $my_ref/$f.txt
    elif ! diff $my_ref/$f.txt capture.txt > capture.diff 2>&1; then
        echo "DIFFERENT: $f"
        head -20 capture.diff
        failed=$((failed + 1))
    fi
done
[ $failed -eq 0 ]
