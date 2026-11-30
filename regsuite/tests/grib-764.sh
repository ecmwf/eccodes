#!/bin/sh

# DESCRIPTION: GRIB-764: Add mean rate parameters for ERA5

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=764
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib

KEYS="shortName,units,name"

g1_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s stepType=avg,paramId=$paramID $sample1 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}
g2_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib2 sample
   $tools_dir/grib_set -s stepType=avg,paramId=$paramID $sample2 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}
g2_wmo()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib2 sample
   $tools_dir/grib_set -s stepType=avg,paramId=$paramID $sample2 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
   
   # Make sure it is not local ecmwf coding
   disc=`$tools_dir/grib_get -p discipline $temp`
   [ "$disc" != "192" ]
}

# model-level version
g2_wmo_ml()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib2 sample
   $tools_dir/grib_set -s stepType=avg,typeOfFirstFixedSurface=105,paramId=$paramID $sample2 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
   
   # Make sure it is not local ecmwf coding
   disc=`$tools_dir/grib_get -p discipline $temp`
   [ "$disc" != "192" ]
}

#########################
# GRIB2 params
#########################
g2_local 235001 "avg_ttswr K s**-1 Time-mean temperature tendency due to short-wave radiation"
g2_local 235002 "avg_ttlwr K s**-1 Time-mean temperature tendency due to long-wave radiation"
g2_local 235003 "avg_ttswrcs K s**-1 Time-mean temperature tendency due to short wave radiation, clear sky"

# 235013 is only set for model levels i.e. hybrid
g2_wmo_ml 235013 "avg_tpf kg m**-2 s**-1 Time-mean total precipitation flux"

g2_wmo 235014 "avg_tdch m**2 s**-1 Time-mean turbulent diffusion coefficient for heat"

# Check total precipitation. No regressions with the addition of the new concept
grib_check_key_equals $my_data/p228.grib2    "paramId,shortName,name" "228228 tp Total Precipitation"
grib_check_key_equals $my_data/p260048.grib2 "paramId,shortName,name" "260048 tprate Total precipitation rate"

#########################
# GRIB1 params
#########################
# g1_local paramId "shortName units name"

g1_local  235020 "avg_surfror kg m**-2 s**-1 Time-mean surface runoff rate"

# Clean up
rm -f $temp
