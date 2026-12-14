#!/bin/sh

# DESCRIPTION: ECC-964: update parameter 171207 with correct shortname

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-964
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,name"

g1_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   info=`$tools_dir/grib_get -M -p $KEYS $temp`
   [ "$info" = "$expected" ]
}

#######################
# GRIB1 representation
#######################
g1_local 171207  "10sia 10 metre wind speed anomaly"

# Clean up
rm -f $temp
