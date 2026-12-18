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

# codes_get_string of every key of some samples, with buffers which are too small for the value
files=""
for s in GRIB1 GRIB2 sh_ml_grib2 BUFR3_local BUFR4 BUFR4_local hdf5 wrap; do
    files="$files $ECCODES_SAMPLES_PATH/$s.tmpl"
done
$EXEC ${test_dir}/codes_get_string_small_buffer $files
