#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

# DESCRIPTION: Usage of ecCodes by https://github.com/ecmwf/pproc-suites
# REQUIRES: network flock
# The usage is replicated in the tools below.

. ./include
. ./apps/apps.inc


# ---------------------------------------------------------
# Replicates the ecCodes usage of pproc-suites (github.com/ecmwf/pproc-suites),
# the suite definitions for post-processing products.
#
# Replicated call sites (paths relative to the repo root):
#  - pproc_suites/scripts/make_pdb.sh:
#      num_fields=$(grib_count $file)
#  - pproc_suites/scripts/fdb_extract.sh:
#      # Extra copy to allow separation of the extracted data into different files,
#      # if the target contains metadata keys in square brackets.
#      grib_copy test.grib $target        (target like ..._[shortName].grib)
#  - pproc_suites/scripts/push_eccharts_filtered.sh:
#      grib_filter -o $ff $filter_script $f
#    with the "grib_filter:" rule of products/aifs/sub/1104/quantile_prob.yaml:
#      if (marsType is "pd") {
#          transient num=lowerLimit;
#          transient den=upperLimit;
#          set productDefinitionTemplateNumber=134;
#          set totalNumberOfQuantiles=den;
#          set quantileValue=num;
#      }
#      write;
#
# Depends on: grib_count, grib_copy with a [key] metadata template in the output
# name, grib_filter -o with the "is" operator, transients, PDT changes and the
# quantile keys (lowerLimit/upperLimit of PDT 9 -> PDT 134 quantileValue).
# ---------------------------------------------------------

label="apps_pproc_suites_test"
filter_script=temp.${label}.filter_script
temp_target="temp.${label}_[shortName].grib"
temp_qin=temp.${label}.quantile_in.grib
temp_ff=temp.${label}_eccharts.grib
temp_pass=temp.${label}.passthrough.grib

input_g2=${data_dir}/regular_latlon_surface.grib2

# make_pdb.sh: number of fields of the extracted file
[ "$(${tools_dir}/grib_count $input_g2)" = "1" ]

# fdb_extract.sh: extra copy with metadata keys in square brackets in the target
${tools_dir}/grib_copy $input_g2 $temp_target
[ -f temp.${label}_2t.grib ]

# push_eccharts_filtered.sh + quantile_prob.yaml: grib_filter with the ecCharts
# quantile rule. The rule reads lowerLimit/upperLimit from messages of mars type
# "pd" (PDT 9 carries them, as in the pipeline inputs).
cat > $filter_script <<'EOF_GF'
if (marsType is "pd") {
    transient num=lowerLimit;
    transient den=upperLimit;
    set productDefinitionTemplateNumber=134;
    set totalNumberOfQuantiles=den;
    set quantileValue=num;
}
write;
EOF_GF
${tools_dir}/grib_set -s marsType=pd,productDefinitionTemplateNumber=9,lowerLimit=10,upperLimit=90 $input_g2 $temp_qin
${tools_dir}/grib_filter -o $temp_ff $filter_script $temp_qin
# the rule converted the message to the quantile PDT 134 and copied the limits
${tools_dir}/grib_get -p productDefinitionTemplateNumber,totalNumberOfQuantiles,quantileValue $temp_ff | grep -q '^134 90 10'

# the rule leaves messages of other mars types unchanged ("write;" only)
${tools_dir}/grib_filter -o $temp_pass $filter_script $input_g2
${tools_dir}/grib_compare $input_g2 $temp_pass

rm -f $filter_script temp.${label}_2t.grib $temp_qin $temp_ff $temp_pass
