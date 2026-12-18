#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: ECC-974: Valgrind error: GRIB2: setting gridType=regular_gg on reduced gaussian grid
# REQUIRES: valgrind

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-974
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrb=$TMPDIR/temp.test.${my_ID}.grib
tempLog=$TMPDIR/temp.test.${my_ID}.log
sample2=$samples_dir/reduced_gg_pl_128_grib2.tmpl

for f in $(regsuite_part $samples_dir/GRIB2.tmpl $samples_dir/*_grib2.tmpl); do
    valgrind --error-exitcode=1 --log-file=$tempLog ${tools_dir}/grib_set -s gridType=regular_gg $f $tempGrb
done


rm -f $tempLog $tempGrb
