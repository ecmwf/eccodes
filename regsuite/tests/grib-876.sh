#!/bin/sh

# DESCRIPTION: GRIB-876: Lightning parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=876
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

#########################
# GRIB1 params
#########################
# g1_local paramId "shortName units name"

g1_local  228050 "litoti km**-2 day**-1 Instantaneous total lightning flash density"
g1_local  228051 "litota1 km**-2 day**-1 Averaged total lightning flash density in the last hour"
g1_local  228052 "licgi km**-2 day**-1 Instantaneous cloud-to-ground lightning flash density"
g1_local  228053 "licga1 km**-2 day**-1 Averaged cloud-to-ground lightning flash density in the last hour"

# Clean up
rm -f $temp
