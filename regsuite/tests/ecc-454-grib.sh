#!/bin/sh

# DESCRIPTION: ECC-454: ERA5 Land parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-454
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib

g2_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib2 sample
   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   info=`$tools_dir/grib_get -p shortName,units,name $temp`
   [ "$info" = "$expected" ]

   info=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
   [ "$info" = "192 228" ]
}

g2_local 228100 "evatc m of water equivalent Evaporation from the top of canopy"
g2_local 228101 "evabs m of water equivalent Evaporation from bare soil"
g2_local 228102 "evaow m of water equivalent Evaporation from open water surfaces excluding oceans"
g2_local 228103 "evavt m of water equivalent Evaporation from vegetation transpiration"

# Clean up
rm -f $temp
