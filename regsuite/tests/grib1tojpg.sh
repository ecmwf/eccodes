#!/bin/sh

# DESCRIPTION: Do the conversion from GRIB1 to GRIB2 and then JPEG packing

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=Grib1ToJPEG
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

files=" \
TDP02060000021300000001.ECM50DG1000001 \
TDD02060000021300000001.ECM50DG1000001 \
"

cd $TMPDIR
for f in $files; do
   gfile=${my_data}/$f
   result="temp.${f}.$this_test.jpg.grib2"
   tmp1=temp.$this_test.1
   tmp2=temp.$this_test.2
   tmp3=temp.$this_test.3

   ${tools_dir}/grib_set -sedition=2,packingType=grid_jpeg $gfile $result
   ${tools_dir}/grib_get -n statistics $gfile  > $tmp1
   ${tools_dir}/grib_get -n statistics $result > $tmp2
   diff $tmp1 $tmp2 >/dev/null

   simple="${f}.$this_test.simple.grib2"
   ${tools_dir}/grib_set -spackingType=grid_simple $result $simple
   ${tools_dir}/grib_get -n statistics $simple  > $tmp3
   diff $tmp1 $tmp3
   rm -f $tmp1 $tmp2 $tmp3 $result $simple
done
