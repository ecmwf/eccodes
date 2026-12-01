#!/bin/sh

# DESCRIPTION: GRIB-1019: New parameters for random fields

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-1019
my_data=${data_dir}/${my_ID}
my_ref=${ref_dir}/${my_ID}

sample1=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$my_ID.grib

KEYS="shortName,units,name"

g1_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp >/dev/null 2>&1
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}

#########################
# GRIB1 params
#########################
# func paramId "shortName units name"

g1_local 213102 "spp2 dimensionless Random pattern 2 for SPP scheme"
g1_local 213150 "spp50 dimensionless Random pattern 50 for SPP scheme"

# Clean up
rm -f $temp
