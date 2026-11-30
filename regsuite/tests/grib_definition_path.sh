#!/bin/sh

# DESCRIPTION: definition path environment variable and local parameter

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=DefPath
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$this_test.grib
tempSample=$TMPDIR/temp.$this_test.tmpl

rm -f $temp $tempSample

curr_defs=`${INFO_TOOL} -d`

# Extend the definition path to include our own directory which has a new parameter called "Satan"!
# export GRIB_DEFINITION_PATH=${my_data}:${curr_defs}
export ECCODES_DEFINITION_PATH=${my_data}:${curr_defs}


# Use this new parameter for encoding and decoding
${tools_dir}/grib_set -s tablesVersion=34 ${samples_dir}/GRIB2.tmpl $tempSample
${tools_dir}/grib_set -s shortName=satan $tempSample $temp 2>/dev/null
set `$tools_dir/grib_get -p paramId $temp`
[ "$1" = "666666" ]

set `$tools_dir/grib_get -p name $temp`
[ "$1" = "Satan" ]


rm -f $temp $tempSample

