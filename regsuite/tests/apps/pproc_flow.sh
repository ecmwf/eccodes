#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/pproc-flow
# REQUIRES: network flock
# The usage is replicated in the tools below.

. ./include
. ./apps/apps.inc


# ---------------------------------------------------------
# Replicates the ecCodes usage of pproc-flow (github.com/ecmwf/pproc-flow),
# which drives post-processing products with the ecCodes command-line tools.
#
# Replicated call sites (paths relative to the repo root):
#  - src/ppflow/product/ecpoint.py (generated product script):
#      output=$(grib_ls -w param=$PARAM $EXTERN_DATASET)      # the script parses
#          the trailer "N of M total messages in 1 files" from the output
#      grib_copy -w param=$PARAM $EXTERN_DATASET $filename.temp
#      grib_set -s date=...,time=...,expver=...,step=... $filename.temp $filename
#      grib_set -s startStep=...,endStep=...,date=$date,time=0000 $file ...
#      grib_copy $(ls *.grib) $INPUT_GRIB
#      grib_ls -n mars $INPUT_GRIB
#  - src/ppflow/utils/scripts.py (compare()/archive()):
#      comp_flags="-P"; grib_compare -f $comp_flags mars_outputs.grib pproc_outputs.grib
#      compare: str = "grib_compare -r"
#  - src/ppflow/product/scripts/compare_tc_prob.sh:
#      grib_compare -f -P "$ref_cache/$fname" "$output_dir/$fname"
#  - src/ppflow/product/scripts/sort_tctracks.sh:
#      bufr_get -f -s unpack=1 -p count,stormIdentifier,longStormName "$from"
#      bufr_copy -f -s unpack=1 "$from" "$wdir/track_[count].bufr"
#
# Depends on: grib_ls (-w where clause, -n mars namespace, output trailer text),
# grib_copy (-w, multiple inputs, [key] output naming), grib_set (-s mars keys
# date/time/expver/step/startStep/endStep, packing keys), grib_compare (-f -P -r),
# bufr_get (-f -s unpack=1 -p), bufr_copy (-f -s unpack=1, [count] output naming).
# ---------------------------------------------------------

label="apps_pproc_flow_test"
temp_ecpoint=temp.${label}.ecpoint
temp_in=temp.${label}.input
temp_a=temp.${label}.a.grib
temp_b=temp.${label}.b.grib
temp_fa=temp.${label}.fa.grib
temp_fb=temp.${label}.fb.grib
temp_repack=temp.${label}.repacked.grib
temp_track="temp.${label}.track_[count].bufr"

input_g1=${data_dir}/regular_latlon_surface.grib1
input_g2=${data_dir}/regular_latlon_surface.grib2
bufr_file=${data_dir}/bufr/tropical_cyclone.bufr

# ecpoint.py: select the parameter from the external dataset with grib_ls -w;
# the product script extracts the match count from the trailer of the output
output=$(${tools_dir}/grib_ls -w param=167 $input_g2)
num_param=$(echo $output | sed -E "s:.*([0-9]+) of ([0-9]+) total messages in 1 files:\1:")
[ "$num_param" = "1" ]

# ecpoint.py: copy the matching message and overwrite its mars identification keys
${tools_dir}/grib_copy -w param=167 $input_g2 $temp_ecpoint.temp
${tools_dir}/grib_set -s date=20240101,time=1200,expver=aaqz,step=6 $temp_ecpoint.temp $temp_ecpoint
# ecpoint.py: the re-labelled dataset carries the new date/time/expver/step
${tools_dir}/grib_get -p date,time,expver,step $temp_ecpoint | grep -q '^20240101 1200 aaqz 6'

# ecpoint.py: set the step range and base date/time of a produced field
${tools_dir}/grib_set -s startStep=5,endStep=6,date=20240101,time=0000 $input_g2 $temp_in
${tools_dir}/grib_get -p endStep,dataDate,dataTime $temp_in | grep -q '^6 20240101 0'
${tools_dir}/grib_set -s startStep=0,endStep=0,date=20240101,time=0000 $input_g2 $temp_in
${tools_dir}/grib_get -p stepRange $temp_in | grep -q '^0$'

# ecpoint.py: collect all produced grib files into the fclib input file
cp $input_g1 $temp_a
cp $input_g2 $temp_b
${tools_dir}/grib_copy $temp_a $temp_b $temp_in
[ "$(${tools_dir}/grib_count $temp_in)" = "2" ]

# ecpoint.py: dump the mars namespace of the assembled input
${tools_dir}/grib_ls -n mars $temp_in | grep -q 'param'

# scripts.py compare()/compare_tc_prob.sh: the MARS and pproc outputs hold the
# same values, so the comparison must succeed (comp_flags="-P" uses the packing
# error as tolerance for the data values)
${tools_dir}/grib_set -r -s bitsPerValue=16 $input_g2 $temp_repack
${tools_dir}/grib_compare -f -P $input_g2 $temp_repack
# compare_tc_prob.sh: a genuine difference makes the comparison fail (comp_fail=1)
set +e
${tools_dir}/grib_compare -f $input_g1 $input_g2
status=$?
set -e
[ $status -ne 0 ]

# scripts.py archive(): grib_compare -r matches messages even in a different order
cp $input_g1 $temp_fa
cat $input_g2 >> $temp_fa
cp $input_g2 $temp_fb
cat $input_g1 >> $temp_fb
${tools_dir}/grib_compare -r $temp_fa $temp_fb

# sort_tctracks.sh: extract the storm identifiers/names of the track file
ids_sorted=$(${tools_dir}/bufr_get -f -s unpack=1 -p count,stormIdentifier,longStormName $bufr_file)
echo "$ids_sorted" | grep -q '1 *27W *IN-FA'
echo "$ids_sorted" | grep -q '3 *71W *71W'
# sort_tctracks.sh: split the track file into one message per file named track_[count].bufr
${tools_dir}/bufr_copy -f -s unpack=1 $bufr_file $temp_track
[ -f temp.${label}.track_1.bufr ]
[ -f temp.${label}.track_2.bufr ]
[ -f temp.${label}.track_3.bufr ]
# sort_tctracks.sh: each split file holds exactly its own storm
${tools_dir}/bufr_get -f -s unpack=1 -p stormIdentifier,longStormName temp.${label}.track_2.bufr | grep -q '70E'
${tools_dir}/bufr_get -f -s unpack=1 -p stormIdentifier,longStormName temp.${label}.track_3.bufr | grep -q '71W'

rm -f $temp_ecpoint.temp $temp_ecpoint $temp_in $temp_a $temp_b $temp_fa $temp_fb $temp_repack \
      temp.${label}.track_[0-9].bufr
