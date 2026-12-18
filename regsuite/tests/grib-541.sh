#!/bin/sh

# DESCRIPTION: GRIB-541 grib nearest on second order packing

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=541
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.${my_ID}

input_simple=simple.grib1
input_2ndOrd=secord.grib1

cd $my_data
POINTS="
  0,11
  0,12
  0,14
  0,16
  8,4
  8.1,6.1
  30,10
  59,11 57,13"

for point in $POINTS; do
  # Convert the simple packing to 2nd order and compare results
  ${tools_dir}/grib_set -r -s packingType=grid_second_order $input_simple $temp
  res1=`${tools_dir}/grib_get -l $point $input_simple`
  res2=`${tools_dir}/grib_get -l $point $temp`
  #echo "res=$res1"
  [ "$res1" = "$res2" ]
done

# Test a grib from our IFS model. One user got a crash!
input=${my_data}/TSD07101200071106001.msg01.bin
res=`${tools_dir}/grib_get -l 47.46,-001.20,4 $input`
[ "$res" = "287.453 287.484 287.687 287.609 " ]
res=`${tools_dir}/grib_get -l 47.46,-001.20,1 $input`
[ "$res" = "287.609  " ]

# Test a second order file with a bitmap
##########################################
input=gen_bitmap.grib
# Convert to second order packing
${tools_dir}/grib_set -r -s packingType=grid_second_order $input $temp
# Check there are missing values
nums=`${tools_dir}/grib_get -p numberOfDataPoints,numberOfCodedValues,numberOfMissing $temp`
[ "$nums" = "5969 4 5965" ]

res=`${tools_dir}/grib_get -l 33,88.5 $temp`
[ "$res" = "9999 5.51552 9999 9999 " ]

res=`${tools_dir}/grib_get -l 28.5,90 $temp`
[ "$res" = "3.51552 9999 5.26552 9999 " ]


rm -f $temp
