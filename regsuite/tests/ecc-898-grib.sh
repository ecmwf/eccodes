#!/bin/sh

# DESCRIPTION: ECC-898: GRIB: Neural network soil moisture data

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-898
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
   info=`$tools_dir/grib_get -M -p $KEYS $temp`
   [ "$info" = "$expected" ]

   t2v=`echo $paramID | cut -c 1-3`
   iop=`echo $paramID | cut -c 4-6`
   $tools_dir/grib_set -s table2Version=$t2v,indicatorOfParameter=$iop $sample1 $temp
   grib_check_key_equals $temp paramId $paramID
}

#########################
# GRIB1 representation
#########################
#         paramId "shortName units name"
g1_local  228070  "smnnob m**3 m**-3 SMOS observed soil moisture retrieved using neural network"
g1_local  228071  "smnner m**3 m**-3 SMOS observed soil moisture uncertainty retrieved using neural network"
g1_local  228072  "smnnrfi % SMOS radio frequency interference probability"
g1_local  228073  "smnnnb dimensionless SMOS number of observations per grid point"
g1_local  228074  "smnntim hour SMOS observation time for the satellite soil moisture data"

# Clean up
rm -f $temp
