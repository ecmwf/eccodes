#!/bin/sh

# DESCRIPTION: GRIB-523: grib_get_data does not query the bitmap for missing values

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=523
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempGrib=$TMPDIR/temp.$my_ID.grib1
tempOut=$TMPDIR/temp.$my_ID.txt
sample1=$samples_dir/GRIB1.tmpl

cd $my_data

#
# Test the case in the bug with 9999 as a valid value
######################################################

# Create a grib with 9999 as a valid value
${tools_dir}/grib_filter -o $tempGrib $my_data/setvals.filt $sample1

# input=sample.9999.grib1
input=$tempGrib
${tools_dir}/grib_get_data   $input > $tempOut
diff $my_ref/sample.9999.ref $tempOut >/dev/null

${tools_dir}/grib_get_data -mXXX $input > $tempOut
diff $my_ref/sample.9999.miss.ref $tempOut >/dev/null

#
# Now regression test on some existing gribs
######################################################
inputs="gen_bitmap.grib mixed.2dsp.grib1"
for input in $inputs; do
  ${tools_dir}/grib_get_data $input > $tempOut
  diff $my_ref/$input.ref $tempOut >/dev/null

  ${tools_dir}/grib_get_data -mXXX $input > $tempOut
  diff $my_ref/$input.miss.ref $tempOut >/dev/null

done

rm -f $tempOut $tempGrib
