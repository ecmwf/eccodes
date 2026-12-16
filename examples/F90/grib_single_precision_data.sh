#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.

. ./include.ctest.sh

# The data values as real(4) arrays, for the packing types of the data files (some of them
# cannot be encoded by the library), in double and in single precision mode
files="
  run_length_packing.grib2 jpeg.grib2 grid_ieee.grib ccsds.grib2
  gen.grib gen_ext.grib gen_ext_boust.grib row.grib second_ord_rbr.grib1 lfpw.grib1
  spherical_model_level.grib2 gfs.complex.mvmu.grib2 mixed.grib"
paths=""
for f in $files; do
    paths="$paths ${data_dir}/$f"
done
ECCODES_SINGLE_PRECISION=0 ${examples_dir}/f_grib_single_precision_packing $paths
ECCODES_SINGLE_PRECISION=1 ${examples_dir}/f_grib_single_precision_packing $paths
