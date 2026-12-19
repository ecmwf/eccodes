#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by the IFS (https://github.com/ecmwf-ifs/ifs-source, CY50R2)
# REQUIRES: network flock
# The usage is replicated in apps/ifs_source.cc (C API of the C++ programs) and
# apps/ifs_source.f90 (Fortran API), which is run three times:
#   - with the test data;
#   - with the parameters of the IFS (ifs_source_parameters.txt: the paramIds NGRB* of
#     arpifs/module/yom_grib_codes.F90 with the step type that GRIB_SET_TIME of
#     arpifs/module/grib_utils_mod.F90:442-549 sets for them). Every parameter must still be
#     encodable in the same editions and keep its shortName;
#   - with the samples of the IFS in the samples path, as test/share/ifs_test/ifs_env.in sets
#     GRIB_SAMPLES_PATH to ifs_samples/grib1_mlgrib2: gg_sfc, sh_sfc (GRIB1) and sh_ml (GRIB2) are
#     used by prepdata/programs/orfit.F90:209, interpo.F90:1701 and grib_set_vtable.F90:134.

. ./include
. ./apps/apps.inc

apps_run_cc ifs_source
apps_run_f90 ifs_source
apps_run_f90 ifs_source "$apps_src_dir/ifs_source_parameters.txt"

ifs_samples=$samp_dir/../ifs_samples/grib1_mlgrib2
if [ $HAVE_MEMFS -eq 0 ] && [ -f $ifs_samples/gg_sfc.tmpl ]; then
    (
        export ECCODES_SAMPLES_PATH=$ifs_samples:$samp_dir
        apps_run_f90 ifs_source "$apps_src_dir/ifs_source_parameters.txt" ifs_samples
    )
fi
