#!/bin/sh

# DESCRIPTION: GRIB-776: Add new parameters for CAPE Shear

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=776
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$my_ID.grib

KEYS="shortName,units,name"

g1_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s stepType=avg,paramId=$paramID $sample1 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}

# g1_local paramId "shortName units name"
g1_local 228044 "capes m**2 s**-2 Convective available potential energy shear"
g1_local 132059 "capei Numeric Convective available potential energy index"
g1_local 132044 "capesi Numeric Convective available potential energy shear index"

# Clean up
rm -f $temp
