#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.

. ./include.ctest.sh

# Setting a real(4) array must work in single and in double precision mode
# (ECCODES_SINGLE_PRECISION) and give the message of the real(8) array of the same values
label="f_grib_set_real4_array"
temp_real8=temp.$label.real8.grib
temp_double=temp.$label.double.grib
temp_single=temp.$label.single.grib

for mode in values force; do
    real8_mode=real8
    [ $mode = force ] && real8_mode=force_real8
    ${examples_dir}/f_grib_set_real4_array $temp_real8 $real8_mode
    ECCODES_SINGLE_PRECISION=0 ${examples_dir}/f_grib_set_real4_array $temp_double $mode
    ECCODES_SINGLE_PRECISION=1 ${examples_dir}/f_grib_set_real4_array $temp_single $mode
    cmp $temp_real8 $temp_double
    cmp $temp_real8 $temp_single
done

rm -f $temp_real8 $temp_double $temp_single
