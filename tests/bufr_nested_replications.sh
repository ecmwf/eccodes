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

# ---------------------------------------------------------------------
# Nested delayed replications: at most 8 levels are supported.
# Deeper nesting must fail with an error rather than crash
# ---------------------------------------------------------------------

label="bufr_nested_replications_test"
tempBufr=temp.$label.bufr
tempFilt=temp.$label.filt
tempLog=temp.$label.log
tempOut=temp.$label.txt

sample_bufr4=$ECCODES_SAMPLES_PATH/BUFR4.tmpl

# 8 levels: OK
cat > $tempFilt <<EOF
set numberOfSubsets = 1;
set observedData = 1;
set compressedData = 0;
set inputDelayedDescriptorReplicationFactor = {1, 1, 1, 1, 1, 1, 1, 2};
set unexpandedDescriptors = {
    115000, 031001, 113000, 031001, 111000, 031001, 109000, 031001,
    107000, 031001, 105000, 031001, 103000, 031001, 101000, 031001,
    012001
};
set pack = 1;
write;
EOF
${tools_dir}/codes_bufr_filter -o $tempBufr $tempFilt $sample_bufr4
${tools_dir}/bufr_dump -p $tempBufr > $tempOut
[ `grep -c airTemperature $tempOut` -eq 2 ]

# 9 levels: should fail
cat > $tempFilt <<EOF
set numberOfSubsets = 1;
set observedData = 1;
set compressedData = 0;
set inputDelayedDescriptorReplicationFactor = {1, 1, 1, 1, 1, 1, 1, 1, 1};
set unexpandedDescriptors = {
    117000, 031001,
    115000, 031001, 113000, 031001, 111000, 031001, 109000, 031001,
    107000, 031001, 105000, 031001, 103000, 031001, 101000, 031001,
    012001
};
set pack = 1;
write;
EOF
set +e
${tools_dir}/codes_bufr_filter -o $tempBufr $tempFilt $sample_bufr4 2>$tempLog
status=$?
set -e
[ $status -ne 0 ]
grep -q "Too many nested delayed replications" $tempLog

# Clean up
rm -f $tempBufr $tempFilt $tempLog $tempOut
