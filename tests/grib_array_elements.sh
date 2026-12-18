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

# Coded values of various packings (the index must be checked against their number)
temp=temp.grib_array_elements.grib
files="constant_width_bitmap.grib gen_ext_spd_2.grib"
# grid_second_order (general extended)
files="$files gen_ext.grib gen_ext_spd_3.grib gen_ext_boust.grib"
for f in $files; do
    $EXEC ${test_dir}/grib_array_elements ${data_dir}/$f values
done
# Boustrophedonic ordering with a bitmap: the index of an element of the values relates to the
# coded values (GRIB-564)
$EXEC ${test_dir}/grib_array_elements ${data_dir}/boustrophedonic.grib1 codedValues
${tools_dir}/grib_set -r -s packingType=grid_complex ${data_dir}/regular_latlon_surface.grib2 $temp
$EXEC ${test_dir}/grib_array_elements $temp codedValues
if [ $HAVE_PNG -eq 1 ]; then
    ${tools_dir}/grib_set -r -s packingType=grid_png ${data_dir}/reduced_gaussian_model_level.grib2 $temp
    $EXEC ${test_dir}/grib_array_elements $temp codedValues
fi
if [ $HAVE_AEC -eq 1 ]; then
    $EXEC ${test_dir}/grib_array_elements ${data_dir}/ccsds.grib2 codedValues
fi
if [ $HAVE_JPEG -eq 1 ]; then
    $EXEC ${test_dir}/grib_array_elements ${data_dir}/jpeg.grib2 codedValues
fi
rm -f $temp
