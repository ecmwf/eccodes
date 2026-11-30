#!/bin/sh

# DESCRIPTION: ECC-575: Add new GRIB fields for lightning

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=575
this_test=ECC-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib

KEYS="shortName,units,name"

g2_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib2 sample
   $tools_dir/grib_set -s stepType=avg,paramId=$paramID $sample2 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}

#########################
# GRIB2 params
#########################
# func paramId "shortName units name"

g2_local 228057 "litota3 km**-2 day**-1 Averaged total lightning flash density in the last 3 hours"
g2_local 228058 "litota6 km**-2 day**-1 Averaged total lightning flash density in the last 6 hours"
g2_local 228059 "licga3 km**-2 day**-1 Averaged cloud-to-ground lightning flash density in the last 3 hours"
g2_local 228060 "licga6 km**-2 day**-1 Averaged cloud-to-ground lightning flash density in the last 6 hours"

# Clean up
rm -f $temp
