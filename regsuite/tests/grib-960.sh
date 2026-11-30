#!/bin/sh

# DESCRIPTION: GRIB-960: New parameter for Energy sector

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=960
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$this_test.grib

KEYS="shortName,units,name"

g1_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}

#########################
# GRIB1 params
#########################
# g1_local paramId "shortName units name"
g1_local  230047 "dsrpvar J m**-2 Direct solar radiation (variable resolution)"

# Check paramID 47 units
$tools_dir/grib_set -s paramId=47 $sample1 $temp   # GRIB1
grib_check_key_equals $temp units "J m**-2"

$tools_dir/grib_set -s stepType=accum,paramId=47 $sample2 $temp   # GRIB2
grib_check_key_equals $temp units "J m**-2"

# Clean up
rm -f $temp
