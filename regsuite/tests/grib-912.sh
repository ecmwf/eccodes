#!/bin/sh

# DESCRIPTION: GRIB-912: Wrong parameter definitions for 131139 and 131151
#  131139  (139.131)    Soil temperature level 1 probability    stl1p
#  131151  (151.131)    Mean sea level pressure probability     mslpp


# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=912
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$this_test.grib

KEYS="shortName,name"

g1_g2_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
   
   # Test with ECMWF grib2 sample
   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}

#########################
# paramId -> "shortName name"
g1_g2_local 131151 "mslpp Mean sea level pressure probability"
g1_g2_local 131139 "stl1p Soil temperature level 1 probability"


# Clean up
rm -f $temp
