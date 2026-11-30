#!/bin/sh

# DESCRIPTION: GRIB-479 Parameter "lapse rate" has incorrect units

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=479
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.grib2
sample_g1=$samples_dir/GRIB1.tmpl
sample_g2=$samples_dir/GRIB2.tmpl
LAPSE_RATE_PID=3019

$tools_dir/grib_set -s paramId=$LAPSE_RATE_PID $sample_g1 $temp
res=`$tools_dir/grib_get -p units $temp`
[ "$res" = "K m**-1" ]

$tools_dir/grib_set -s paramId=$LAPSE_RATE_PID $sample_g2 $temp
res=`$tools_dir/grib_get -p units $temp`
[ "$res" = "K m**-1" ]


# Clean up
rm -f $temp
