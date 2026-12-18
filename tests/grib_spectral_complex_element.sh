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

# Single elements of spectral complex fields, with the legacy code and with the ecpack_spectral_complex library
files="${data_dir}/spectral_complex.grib1 ${data_dir}/spherical_model_level.grib1 ${data_dir}/spherical_model_level.grib2
       ${data_dir}/spherical_pressure_level.grib1 ${data_dir}/spherical_pressure_level.grib2"

ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=0 $EXEC ${test_dir}/grib_spectral_complex_element $files
ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1 $EXEC ${test_dir}/grib_spectral_complex_element $files
