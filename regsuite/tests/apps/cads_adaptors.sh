#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/cads-adaptors
# REQUIRES: network flock
# The usage is replicated in apps/cads_adaptors.cc (C API), the tools below.

. ./include
. ./apps/apps.inc

apps_run_cc cads_adaptors

# ---------------------------------------------------------------------------
# Repository: cads-adaptors (https://github.com/ecmwf/cads-adaptors)
#
# Replicates the external ecCodes tool usage of the format convertor:
# - cads_adaptors/tools/convertors.py result_to_netcdf_legacy_files():
#     runs "grib_to_netcdf -S param -o <out.nc> <in.grib>" (the default command
#     in that function; cads-catalogue datasets configure the same system_call
#     "/opt/ecmwf/eccodes/bin/grib_to_netcdf -S param -o {{outfile}} {{infile}}")
#     and then checks that the output file exists:
#     "netcdf_cdm conversion failed - no output file" (convert_grib.py).
# - The "split_on param" behaviour is what the adaptor relies on: one output
#     netCDF variable per parameter when several parameters are in the input.
#
# The grib_filter call in the same function takes its rules from the dataset
# configuration (not shipped in the repository), so it is not replicated here.
# ---------------------------------------------------------------------------


label="apps_cads_adaptors_test"
tempNc=temp.${label}.nc
tempGrib=temp.${label}.grib

# Two parameters in one input file, like an ERA5/CAMS style grib request group.
# The app feeds the merged grib file to grib_to_netcdf with "-S param".
${tools_dir}/grib_copy ${data_dir}/regular_latlon_surface.grib1 temp.${label}.a.grib
${tools_dir}/grib_set -s paramId=130 ${data_dir}/regular_latlon_surface.grib1 temp.${label}.b.grib
cat temp.${label}.a.grib temp.${label}.b.grib > $tempGrib

# convertors.py: grib_to_netcdf -S param -o <outfile> <infile> (only with NetCDF support)
if [ -x ${tools_dir}/grib_to_netcdf ]; then
    ${tools_dir}/grib_to_netcdf -S param -o $tempNc $tempGrib

    # convert_grib.py: "netcdf_cdm conversion failed - no output file"
    [ -s $tempNc ]
fi

rm -f $tempNc $tempGrib temp.${label}.a.grib temp.${label}.b.grib
