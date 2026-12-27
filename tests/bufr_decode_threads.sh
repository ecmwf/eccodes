#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

. ./include.ctest.sh

label="bufr_decode_threads_test"
temp_dir=tempdir.${label}

NUM_THREADS=4
PROG="${test_dir}/bufr_decode_threads"

rm -fr $temp_dir
mkdir -p $temp_dir
cd $temp_dir

# All the test BUFR files in one: the threads decode messages of many
# different templates and tables at the same time
input=all.bufr
bufr_files=`cat ${data_dir}/bufr/bufr_data_files.txt`
for bf in ${bufr_files}; do
    cat ${data_dir}/bufr/$bf >> $input
done

# The program decodes every message in parallel then serially, and fails if they differ
for n in 2 $NUM_THREADS 8; do
    $PROG $input $n
done

# Clean up
cd $test_dir
rm -fr $temp_dir
