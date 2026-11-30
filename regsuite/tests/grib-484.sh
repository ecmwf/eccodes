#!/bin/sh

# DESCRIPTION: GRIB-484 grib_find_nearest returns wrong points for GRIB 2

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=484
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.${my_ID}

# lat/lon point
POINT="13.5,300.66"

#grib2file=${my_data}/133_201402191200_91.grib2
#res=`${tools_dir}/grib_get -l $POINT,1  $grib2file`
#[ "$res" = "0.000108302  " ]

cd $my_data
grib2file=133_201402191200_91.grib2

${tools_dir}/grib_ls -l $POINT $grib2file | grep -v ' messages in ' > $temp
diff $my_ref/133_201402191200_91.grib2.ref  $temp >/dev/null

rm -f $temp

