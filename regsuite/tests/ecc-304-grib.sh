#!/bin/sh

# DESCRIPTION: ECC-304: New wave parameters as requested by member state users

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-304
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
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

g1_local  140112 "wefxm W m**-1 Wave energy flux magnitude"
g1_local  140113 "wefxd Degree true Wave energy flux mean direction"
g1_local  140114 "h1012 m Significant wave height of all waves with periods within the inclusive range from 10 to 12 seconds"
g1_local  140115 "h1214 m Significant wave height of all waves with periods within the inclusive range from 12 to 14 seconds"
g1_local  140116 "h1417 m Significant wave height of all waves with periods within the inclusive range from 14 to 17 seconds"
g1_local  140117 "h1721 m Significant wave height of all waves with periods within the inclusive range from 17 to 21 seconds"
g1_local  140118 "h2125 m Significant wave height of all waves with periods within the inclusive range from 21 to 25 seconds"
g1_local  140119 "h2530 m Significant wave height of all waves with periods within the inclusive range from 25 to 30 seconds"

# Clean up
rm -f $temp
