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

# A precision that cannot be coded must not silently become a constant field.
# Run with the legacy and the new simple packing.
${test_dir}/grib_precision_too_large
ECCODES_USE_ECPACK_SIMPLE=1 ${test_dir}/grib_precision_too_large
