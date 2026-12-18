#!/bin/sh

# DESCRIPTION: GRIB-796: 'include' statement in definitions does not search GRIB_DEFINITION_PATH

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=796
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

curr_defs=`${INFO_TOOL} -d`

# Extend the definition path to include our own directory which contains
# two definition files with the "include" statement
export ECCODES_DEFINITION_PATH=${my_data}/definitions:${curr_defs}


${tools_dir}/grib_ls $sample1 >/dev/null
${tools_dir}/grib_ls $sample2 >/dev/null

# Our copied definition files define the extra key "testing_testing"
grib_check_key_equals $sample1 testing_testing 99
grib_check_key_equals $sample2 testing_testing 99
