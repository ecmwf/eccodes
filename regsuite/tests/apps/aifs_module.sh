#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/aifs-module
# REQUIRES: network flock
# The usage is replicated in the tools below.

. ./include
. ./apps/apps.inc

# ---------------------------------------------------------
# Usage of ecCodes by https://github.com/ecmwf/aifs-module:
# aifs-compo-single/0.1/prepare-templates.sh makes the output templates of the model from
# retrieved fields (pressure level, model level, surface; N128):
#   grib_set -d 0 template-${levtype}.grib ...: all values 0
#   grib_set -s tablesVersion=33 template-ml.grib ...: an older version of the GRIB tables
# The other ecCodes usage of the repository goes through earthkit-data (see earthkit_data.cc).
# ---------------------------------------------------------


label="apps_aifs_module_test"
tempGrib=temp.$label.grib
tempOut=temp.$label.out

for levtype in pl ml sfc; do
    case $levtype in
        pl)  sample=reduced_gg_pl_128_grib2 ;;
        ml)  sample=reduced_gg_ml_grib2 ;;
        sfc) sample=reduced_gg_sfc_grib2 ;;
    esac
    # A template: the field with all values 0, keys unchanged
    ${tools_dir}/grib_set -d 0 $samp_dir/$sample.tmpl $tempGrib.$levtype
    [ "$(${tools_dir}/grib_get -p min,max,numberOfMissing $tempGrib.$levtype)" = "0 0 0" ]
    [ "$(${tools_dir}/grib_get -p paramId,typeOfLevel $tempGrib.$levtype)" = "$(${tools_dir}/grib_get -p paramId,typeOfLevel $samp_dir/$sample.tmpl)" ]
done

# The model level template with the tables of version 33: the parameter is unchanged
${tools_dir}/grib_set -s tablesVersion=33 $tempGrib.ml $tempGrib
${tools_dir}/grib_get -p tablesVersion,paramId,shortName,level $tempGrib > $tempOut
[ "$(cat $tempOut)" = "33 $(${tools_dir}/grib_get -p paramId,shortName,level $tempGrib.ml)" ]

rm -f $tempGrib $tempGrib.pl $tempGrib.ml $tempGrib.sfc $tempOut
