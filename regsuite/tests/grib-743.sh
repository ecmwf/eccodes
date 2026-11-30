#!/bin/sh

# DESCRIPTION: GRIB-743 Geometric Vertical Velocity

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=743
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib

KEYS="paramId,shortName,units,name"

testp()
{
   paramID=$1
   expected=$2

   # GRIB edition 2 only
   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   r=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$r" = "$expected" ]
 
}

testp 260238 "260238 wz m s**-1 Geometric vertical velocity"

rm -f $temp
