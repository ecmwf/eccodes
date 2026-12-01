#!/bin/sh

# DESCRIPTION: GRIB-965: ensms mn2t6 (and cie) em es retrieval
# DISABLED: disabled in the original regression suite

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-965
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}

# Edition 1
# ----------
sample=$samples_dir/GRIB1.tmpl
for t in em es; do
   for sn in mn2t3 mx2t3 mn2t6 mx2t6; do
      ${tools_dir}/grib_set -s stream=enfo,type=$t,stepType=accum,startStep=5,endStep=7,shortName=$sn $sample $temp
      grib_check_key_equals $temp mars.stream,mars.type,mars.step "enfo $t 7"
   done
done


# Edition 2
# ----------
sample=$samples_dir/gg_sfc_grib2.tmpl
for t in em es; do
   for sn in mn2t3 mx2t3; do
      ${tools_dir}/grib_set -s stream=enfo,type=$t,stepType=accum,startStep=5,shortName=$sn $sample $temp
      # end step will be 5 + 3
      grib_check_key_equals $temp mars.stream,mars.type,mars.step "enfo $t 8"
   done
   for sn in mn2t6 mx2t6; do
      ${tools_dir}/grib_set -s stream=enfo,type=$t,stepType=accum,startStep=5,shortName=$sn $sample $temp
      # end step will be 5 + 6
      grib_check_key_equals $temp mars.stream,mars.type,mars.step "enfo $t 11"
   done
done

rm -f $temp
