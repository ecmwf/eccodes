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

# codes_set_float_array must give the message of codes_set_double_array with d[i]=(double)v[i],
# for every packing: simple packing with and without the new implementation (ECCODES_USE_ECPACK_SIMPLE) and
# CCSDS with and without ecpack_ccsds (ECCODES_USE_ECPACK_CCSDS). The environment variables are read once per
# process: one program run per mode.
# GRIB2 grid_simple (test_file.grib2), grid_ccsds (ccsds_szip.grib2), both with a bitmap
# (reduced_latlon_surface.grib2), a constant field (constant_field.grib2), GRIB1 grid_simple
# with and without a bitmap (regular_latlon_surface.grib1, sst_globus0083.grib) and a sample

label="grib_set_float_array_test"
tempCcsdsBitmap=temp.$label.ccsds_bitmap.grib2
${tools_dir}/grib_set -r -s packingType=grid_ccsds ${data_dir}/reduced_latlon_surface.grib2 $tempCcsdsBitmap

files="${data_dir}/test_file.grib2 ${data_dir}/ccsds_szip.grib2 ${data_dir}/reduced_latlon_surface.grib2 $tempCcsdsBitmap
       ${data_dir}/constant_field.grib2 ${data_dir}/regular_latlon_surface.grib1 ${data_dir}/sst_globus0083.grib ${samp_dir}/GRIB2.tmpl"

for ecpack_ccsds in 0 1; do
    for sp in 0 1; do
        ECCODES_USE_ECPACK_CCSDS=$ecpack_ccsds ECCODES_USE_ECPACK_SIMPLE=$sp ${test_dir}/grib_set_float_array $files
    done
done

# Spectral complex packing: the legacy code, the ecpack_spectral_complex library, and the library with the
# optimal laplacian operator
spectral="${data_dir}/spectral_complex.grib1 ${data_dir}/spherical_model_level.grib1 ${data_dir}/spherical_model_level.grib2
          ${data_dir}/spherical_pressure_level.grib1 ${data_dir}/spherical_pressure_level.grib2
          ${samp_dir}/sh_ml_grib1.tmpl ${samp_dir}/sh_ml_grib2.tmpl ${samp_dir}/sh_pl_grib2.tmpl"
env -u ECCODES_USE_ECPACK_SPECTRAL_COMPLEX ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=legacy ${test_dir}/grib_set_float_array $spectral
ECCODES_USE_ECPACK_SPECTRAL_COMPLEX=1 ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=legacy ${test_dir}/grib_set_float_array $spectral
ECCODES_ECPACK_SPECTRAL_COMPLEX_OPERATOR=optimal ${test_dir}/grib_set_float_array $spectral

rm -f $tempCcsdsBitmap
