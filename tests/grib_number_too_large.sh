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

# A number that cannot be coded must be reported as an error, not kill the process
${test_dir}/grib_number_too_large ibm
# The laplacian operator of the legacy fit: the optimal operator (ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal) can code this field
ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=legacy ${test_dir}/grib_number_too_large binary_scale_factor
