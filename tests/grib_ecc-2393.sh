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

# ---------------------------------------------------------
# ECC-2393: Spectral complex packing aborts for fields with
# a very steep spectrum (SPP random patterns 213131-213160)
# ---------------------------------------------------------

# The legacy code, the ecpack_spectral_complex library, and the library with the optimal laplacian operator
$EXEC ${test_dir}/grib_ecc-2393
ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1 $EXEC ${test_dir}/grib_ecc-2393
ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal $EXEC ${test_dir}/grib_ecc-2393
