#!/bin/sh

# DESCRIPTION: GRIB-738 Incorrect units for table 172
# DISABLED: legacy test

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=738
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib

params_inst="
 172145
 172197
"

# See https://jira.ecmwf.int/browse/ECC-1882
#params_stat="172149"
#for p in $params_stat; do
#   $tools_dir/grib_set -s stepType=avg,paramId=$p $sample1 $temp
#   grib_check_key_equals $temp units "W m**-2"
#   $tools_dir/grib_set -s stepType=avg,paramId=$p $sample2 $temp
#   grib_check_key_equals $temp units "W m**-2"
#done

for p in $params_inst; do
   $tools_dir/grib_set -s paramId=$p $sample1 $temp
   grib_check_key_equals $temp units "W m**-2"
   $tools_dir/grib_set -s paramId=$p $sample2 $temp
   grib_check_key_equals $temp units "W m**-2"
done


# Clean up
rm -f $temp
