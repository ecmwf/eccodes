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

# In a multi-field GRIB2 message, a field without a bitmap (bitMapIndicator=255) must not
# replace the bitmap reused by a later field (bitMapIndicator=254)
tempGrib=temp.grib_bitmap_reuse.grib
$EXEC ${test_dir}/grib_bitmap_reuse explicit $tempGrib
$EXEC ${test_dir}/grib_bitmap_reuse reuse $tempGrib
rm -f $tempGrib
