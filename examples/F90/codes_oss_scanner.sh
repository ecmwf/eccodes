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

# Fortran calls on crafted messages reported by the Anthropic OSS Scanner.
# The arrays passed are too small for the values: the calls must fail with a status
# (-6: array too small) instead of writing beyond the arrays.

label="examples_f_codes_oss_scanner"
tempIn=temp.$label.in
tempOut=temp.$label.out


# ANT-2026-3W07U2TJ: codes_get_string_array into strings shorter than the values
# ------------------------------------------------------------------------------
printf 'BUFR\000\001^\004\000\000\026\000\000b\000\000\000\000\000\000\000\037\000\007\344\001\001\000\000\000\000\000\021\000\000\001\200\001\017\210\377\001\017\210\000\001\017\000' > $tempIn
printf '\001+\000AAAAAAAAAAAAAAAAAAAABBBBBBBBBBBBBBBBBBBBBBBBB' >> $tempIn
printf 'BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB' >> $tempIn
printf 'BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB' >> $tempIn
printf 'BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB' >> $tempIn
printf 'BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB' >> $tempIn
printf 'BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBCCCCCCCCCC' >> $tempIn
printf 'CCCCCCCCCC7777' >> $tempIn
${examples_dir}/f_codes_oss_scanner string_array $tempIn > $tempOut 2>&1
grep -q "string_array status=-6" $tempOut


# Clean up
rm -f $tempIn $tempOut
