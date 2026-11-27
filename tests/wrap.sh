#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# Tests for WRAP

. ./include.ctest.sh
label="wrap_test"
tempOut=temp.${label}.out
tempTxt=temp.${label}.txt
tempRef=temp.${label}.ref
tempWrap=temp.${label}.wrap

input=$ECCODES_SAMPLES_PATH/wrap.tmpl

${tools_dir}/grib_dump -TA -O $input
id=`${tools_dir}/grib_get -TA -p identifier $input`
[ "$id" = "WRAP" ]

echo 'print "[data]";' | ${tools_dir}/grib_filter -TA - $input

# totalLength too small for the headers: the length of the blob is negative
printf 'WRAP\0\0\0\0\0\0\0\021\0007777' > $tempWrap
${tools_dir}/grib_dump -TA -O $tempWrap > $tempOut 2>&1
grep -q "Invalid length" $tempOut

# Clean up
rm -f $tempOut $tempRef $tempTxt $tempWrap
