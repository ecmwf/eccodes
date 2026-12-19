#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: encoding and decoding of edge cases of the fields of the ECMWF applications
# REQUIRES: aec jpeg
#
# apps_edges encodes computed fields (smooth, constant, with missing values, large and tiny
# ranges, negative, integers) with every packing type of the templates of the applications and
# several bits per value, and prints hashes of the messages and of the decoded values; the
# reference is $ref_dir/APPS_EDGES/apps_edges.txt. Any difference, also a single bit, fails.
#
# After an intended change, write the reference again with ECCODES_REGSUITE_APPS_UPDATE=1.

. ./include

cd $TMPDIR
$CXX -std=c++17 -O2 $ECCODES_CFLAGS -DECCODES_APPS_HAVE_AEC=$HAVE_AEC -DECCODES_APPS_HAVE_JPEG=$HAVE_JPEG \
    ${ASAN_COMPILE_FLAGS:-} $test_dir/apps_reference/apps_edges.cc $ECCODES_LIBS -o apps_edges
./apps_edges > apps_edges.txt 2> /dev/null
if [ -n "${ECCODES_REGSUITE_APPS_UPDATE:-}" ]; then
    cp apps_edges.txt $ref_dir/APPS_EDGES/apps_edges.txt
fi
diff $ref_dir/APPS_EDGES/apps_edges.txt apps_edges.txt
