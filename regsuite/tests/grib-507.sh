#!/bin/sh

# DESCRIPTION: GRIB-507 New parameters for additional 40r3 diagnostics

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=507
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib1

KEYS="paramId,shortName,units,name"

test_g1()
{
   paramID=$1
   expected=$2
   
   # Test with ECMWF sample grib
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   res=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$res" = "$paramID $expected" ]
}

test_g2()
{
   paramID=$1
   expected=$2
   
   # Test with ECMWF sample grib
   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   res=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$res" = "$paramID $expected" ]
}

#        paramId shortName units name
test_g1  228029  "i10fg m s**-1 Instantaneous 10 metre wind gust"
test_g1  228222  "mxtpr3 kg m**-2 s**-1 Maximum total precipitation rate in the last 3 hours"
test_g1  228223  "mntpr3 kg m**-2 s**-1 Minimum total precipitation rate in the last 3 hours"
test_g1  228224  "mxtpr6 kg m**-2 s**-1 Maximum total precipitation rate in the last 6 hours"
test_g1  228225  "mntpr6 kg m**-2 s**-1 Minimum total precipitation rate in the last 6 hours"
test_g1  228226  "mxtpr kg m**-2 s**-1 Maximum total precipitation rate since previous post-processing"
test_g1  228227  "mntpr kg m**-2 s**-1 Minimum total precipitation rate since previous post-processing"
test_g1  228218  "crr kg m**-2 s**-1 Convective rain rate"
test_g1  228219  "lsrr kg m**-2 s**-1 Large scale rain rate"
test_g1  228220  "csfr kg m**-2 s**-1 Convective snowfall rate water equivalent"
test_g1  228221  "lssfr kg m**-2 s**-1 Large scale snowfall rate water equivalent"
test_g1  228217  "ilspf Proportion Instantaneous large-scale precipitation fraction"
test_g1  228088  "tcslw kg m**-2 Total column supercooled liquid water"

test_g2  228030  "rhw % Relative humidity with respect to water"
test_g2  228031  "rhi % Relative humidity with respect to ice"
#test_g2  228033  "fspc Proportion Fraction of stratiform precipitation cover"
test_g2  228034  "fcpc Proportion Fraction of convective precipitation cover"

# Clean up
rm -f $temp
