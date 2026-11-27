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

# Float arrays and elements of array keys must match their double arrays
# (and must not be decoded from the wrong place in the message)

# Spectral coefficients
for sample in sh_ml_grib1 sh_ml_grib2 sh_pl_grib1 sh_pl_grib2; do
    for key in packedValues unpackedValues values; do
        $EXEC ${test_dir}/grib_array_elements $ECCODES_SAMPLES_PATH/$sample.tmpl $key
    done
done
