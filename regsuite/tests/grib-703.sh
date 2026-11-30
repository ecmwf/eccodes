#!/bin/sh

# DESCRIPTION: GRIB-703 New parameters fo French EUROSIP partners

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=703
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$my_ID.grib

KEYS="paramId,shortName,units,name"

testp()
{
   paramID=$1
   expected=$2
   
   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}

testp 174097  "174097 sisnthick m Sea ice snow thickness"
testp 174098  "174098 sithick m Sea-ice thickness"

# Clean up
rm -f $temp
