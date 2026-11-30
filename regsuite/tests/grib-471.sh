#!/bin/sh

# DESCRIPTION: GRIB-471 Duplicated GRIB2 parameter representations

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=471
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB2.tmpl

temp=$TMPDIR/temp.$my_ID.grib2
sample2=$TMPDIR/sample.$my_ID.grib2

KEYS="paramId,shortName,units,name"

testp()
{
   paramID=$1
   expected=$2
   
   # First test with ECMWF sample grib
   $tools_dir/grib_set -s paramId=$paramID $sample $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
   
   # Now change the centre so it's not ecmwf
   $tools_dir/grib_set -s centre=250 $sample $sample2
   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
   
}
test_accum()
{
   paramID=$1
   expected=$2
   
   # First test with ECMWF sample grib
   $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
   
   # Now change the centre so it's not ecmwf
   $tools_dir/grib_set -s centre=250 $sample $sample2
   $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample2 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
   
}

testp 129  "129 z m**2 s**-2 Geopotential"
testp 138  "138 vo s**-1 Vorticity (relative)"
test_accum 145  "145 bld J m**-2 Time-integrated boundary layer dissipation"
testp 155  "155 d s**-1 Divergence"
testp 157  "157 r % Relative humidity"
testp 165  "165 10u m s**-1 10 metre U wind component"
testp 166  "166 10v m s**-1 10 metre V wind component"


# Clean up
rm -f $temp $sample2
