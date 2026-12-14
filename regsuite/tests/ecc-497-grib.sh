#!/bin/sh

# DESCRIPTION: ECC-497 New parameters needed for system 5 seasonal forecast

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-497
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
g1_local   171024  "lmlta K Lake mix-layer temperature anomaly"
g1_local   171025  "licda m Lake ice depth anomaly"

# Clean up
rm -f $temp
