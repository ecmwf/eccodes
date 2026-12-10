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

label="grib_to_ppm_test"
tempOut=temp.$label.txt
tempRef=temp.$label.ref
tempGrib=temp.$label.grib

if [ ! -x "${tools_dir}/grib2ppm" ]; then
    exit 0
fi

# No options
${tools_dir}/grib2ppm

${tools_dir}/grib2ppm -l 6 -u 7 -c $data_dir/sample.grib2  > $tempOut
${tools_dir}/grib2ppm $data_dir/sample.grib2  > $tempOut

# More than one input file
cat $tempOut $tempOut > $tempRef
${tools_dir}/grib2ppm $data_dir/sample.grib2 $data_dir/sample.grib2 > $tempOut
cmp $tempRef $tempOut

# Message with no values
${tools_dir}/grib_set -s numberOfValues=0 $ECCODES_SAMPLES_PATH/GRIB2.tmpl $tempGrib
set +e
${tools_dir}/grib2ppm $tempGrib > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Message has no values" $tempOut

# Clean up
rm -f $tempOut $tempRef $tempGrib
