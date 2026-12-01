#!/bin/sh
# DESCRIPTION: HPCM-5 GRIB API: grib_ls on key "numberOfEffectiveValues" fails

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=HPCM-5
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

grib_file=$my_data/iniggsfc.grib1
${tools_dir}/grib_ls -p numberOfDataPoints      $grib_file >/dev/null
${tools_dir}/grib_ls -p numberOfEffectiveValues $grib_file >/dev/null
