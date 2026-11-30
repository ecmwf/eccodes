#!/bin/sh

# DESCRIPTION: GRIB-697: GPP and Reco flux adjustment coefficients

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=697
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$my_ID.grib

KEYS="shortName,units,name"

testp()
{
   paramID=$1
   expected=$2
   
   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}

testp 228078  "gppbfas dimensionless GPP coefficient from Biogenic Flux Adjustment System"
testp 228079  "recbfas dimensionless Rec coefficient from Biogenic Flux Adjustment System"

# Clean up
rm -f $temp
