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
# An array key that decodes doubles (e.g. values, pv), read as integers,
# gives all its values, truncated
# ---------------------------------------------------------------------
label="grib_double_array_as_long_test"
tempGrib=temp.${label}.grib
tempFilt=temp.${label}.filt
tempOut=temp.${label}.out

for sample in regular_ll_sfc_grib1 regular_ll_sfc_grib2; do
    # 496 values of 2.7
    ${tools_dir}/grib_set -d 2.7 ${samp_dir}/${sample}.tmpl $tempGrib

    echo 'print "[values:i!1]";' > $tempFilt
    ${tools_dir}/grib_filter $tempFilt $tempGrib | tr -s ' \r\n' '\n' > $tempOut
    [ "$(sort -u $tempOut)" = "2" ]
    [ $(wc -l < $tempOut) -eq 496 ]
done

# Hybrid level coefficients: 92 of A, then 92 of B, the last of which is 1
echo 'print "[pv:i!1]";' > $tempFilt
${tools_dir}/grib_filter $tempFilt ${samp_dir}/sh_ml_grib2.tmpl | tr -s ' \r\n' '\n' > $tempOut
[ $(wc -l < $tempOut) -eq 184 ]
[ "$(tail -1 $tempOut)" = "1" ]

# One integer of an array is still an error, as one double is
set +e
${tools_dir}/grib_get -p values:i $tempGrib > $tempOut 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Passed array is too small" $tempOut

rm -f $tempGrib $tempFilt $tempOut
