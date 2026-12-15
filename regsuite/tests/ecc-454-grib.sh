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
   number=$2
   expected=$3

   # Test with ECMWF grib2 sample
   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   info=`$tools_dir/grib_get -p shortName,units,name $temp`
   [ "$info" = "$expected" ]

   # ECC-2389: local encoding in discipline 0, category 1 (local table 4.2.0.1)
   info=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber,localTablesVersion,typeOfStatisticalProcessing $temp`
   [ "$info" = "0 1 $number 1 1" ]

   # The old encoding (discipline 192, category 228) still decodes to the same parameter
   legacy_number=`expr $paramID - 228000`
   $tools_dir/grib_set -s discipline=192,parameterCategory=228,parameterNumber=$legacy_number $sample2 $temp
   info=`$tools_dir/grib_get -p paramId $temp`
   [ "$info" = "$paramID" ]
}

g2_local 228100 203 "evatc m of water equivalent Evaporation from the top of canopy"
g2_local 228101 204 "evabs m of water equivalent Evaporation from bare soil"
g2_local 228102 205 "evaow m of water equivalent Evaporation from open water surfaces excluding oceans"
g2_local 228103 206 "evavt m of water equivalent Evaporation from vegetation transpiration"

# Clean up
rm -f $temp
