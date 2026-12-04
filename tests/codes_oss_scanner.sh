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

# Regression tests for crafted messages reported by the Anthropic OSS Scanner.
# Each case builds a small invalid message and checks that the tools report an error
# (or decode it safely) instead of reading or writing outside their buffers.

label="codes_oss_scanner_test"
tempIn=temp.$label.in
tempOut=temp.$label.out
tempText=temp.$label.txt
tempFilt=temp.$label.filt

# A process killed by a signal exits with 128+signal (e.g. 134 SIGABRT, 139 SIGSEGV).
# The tools exit with the (negative) ecCodes error code, i.e. 160 or more
is_crash()
{
    [ $1 -gt 128 ] && [ $1 -lt 160 ]
}

# Run a command which must fail with an error, not crash
# Usage: expect_error "message" command args...
expect_error()
{
    _msg=$1
    shift
    set +e
    "$@" > $tempText 2>&1
    _status=$?
    set -e
    if [ $_status -eq 0 ] || is_crash $_status; then
        echo "Expected an error (not a crash) from: $*  (status=$_status)"
        cat $tempText
        exit 1
    fi
    grep -q "$_msg" $tempText
}

# Run a command which must not crash (it may or may not report an error)
# Usage: expect_no_crash command args...
expect_no_crash()
{
    set +e
    "$@" > $tempText 2>&1
    _status=$?
    set -e
    if is_crash $_status; then
        echo "Crash in: $*  (status=$_status)"
        cat $tempText
        exit 1
    fi
}


# Clean up
rm -f $tempIn $tempOut $tempText $tempFilt
