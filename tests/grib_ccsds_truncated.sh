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

# Decoding a truncated CCSDS data section must fail, with libaec and with ecpack_ccsds
# (without AEC the default is ecpack_ccsds)
${test_dir}/grib_ccsds_truncated
if [ $HAVE_AEC -eq 1 ]; then
    ECCODES_USE_ECPACK_CCSDS=1 ${test_dir}/grib_ccsds_truncated
fi
