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


# Clean up
rm -f $tempIn $tempOut
