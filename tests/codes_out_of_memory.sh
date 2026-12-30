#!/bin/sh
# (C) Copyright 2026- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

. ./include.ctest.sh

# ---------------------------------------------------------------------
# A request for memory which fails gives an error: not the end of the
# process, and not a success with a wrong result. See the .cc file.
#
# Only a part of the requests is tried here, as each one is a run of its
# own. The steps are prime numbers, to reach different places. To try all:
#   codes_out_of_memory SCENARIO FILE 1
# ---------------------------------------------------------------------

label="codes_out_of_memory_test"
tempGrib=temp.$label.grib

# The samples of the source: a build with MEMFS has none in a directory
samples=$proj_dir/samples

out_of_memory="${test_dir}/codes_out_of_memory"

$out_of_memory step       $samples/GRIB2.tmpl                  211
$out_of_memory template   $samples/GRIB2.tmpl                  397
$out_of_memory local      $samples/GRIB2.tmpl                  397
$out_of_memory edition    $samples/reduced_gg_pl_32_grib1.tmpl 499
$out_of_memory grid       $samples/regular_ll_sfc_grib2.tmpl   211
$out_of_memory packing    $samples/regular_ll_sfc_grib2.tmpl   211
$out_of_memory geography  $samples/reduced_gg_pl_32_grib2.tmpl 211
$out_of_memory geography  $samples/regular_ll_sfc_grib2.tmpl   211
$out_of_memory geography  $samples/polar_stereographic_pl_grib2.tmpl 41
$out_of_memory read       $samples/sh_sfc_grib1.tmpl           1997
$out_of_memory bufr_read  $samples/BUFR4_local_satellite.tmpl  397
$out_of_memory bufr_write $samples/BUFR4.tmpl                  211

cat $samples/regular_ll_pl_grib2.tmpl $samples/reduced_gg_pl_32_grib2.tmpl $samples/regular_ll_sfc_grib2.tmpl > $tempGrib
$out_of_memory index    $tempGrib 211
$out_of_memory fieldset $tempGrib 211

# Clean up
rm -f $tempGrib
