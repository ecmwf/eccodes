#!/bin/sh

# DESCRIPTION: ECC-1665: GRIB2: Move parameters to pseudo-centre uerra

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1665
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempUerraSample=$TMPDIR/temp.test.${my_ID}.uerra.tmpl
temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl
$tools_dir/grib_set -s productionStatusOfProcessedData=8 $sample2 $tempUerraSample
KEYS="shortName,units,name"

test_uerra()
{
   paramID=$1
   expected=$2

   $tools_dir/grib_set -s stepType=accum,paramId=$paramID $tempUerraSample $temp
   res=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$res" = "$expected" ]
}

test_uerra 260085 "sdsgso m Standard deviation of sub-grid scale orography"
test_uerra 260107 "cdcb m Cloud base"
test_uerra 260264 "tidirswrf J m**-2 Time-integrated surface direct short wave radiation flux"
test_uerra 260428 "adlwrf_cs J m**-2 Accumulated surface downward long-wave radiation flux, clear sky"


rm -f $temp $tempUerraSample
