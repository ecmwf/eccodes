#!/bin/sh

# DESCRIPTION: GRIB-869: Adding 4 new surface parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=869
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
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}

g2_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib2 sample
   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}

g2_wmo()
{
   paramID=$1
   expected=$2

   # Test with non-ECMWF grib2 sample
   $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}


#########################
# GRIB1 params
#########################
# func paramId "shortName units name"

g1_local 228046 "hcct m Height of convective cloud top"
g1_local 228047 "hwbt0 m Height of zero-degree wet-bulb temperature"
g1_local 228048 "hwbt1 m Height of one-degree wet-bulb temperature"

g1_local 260109 "ceil m Ceiling"
# Special rule for table2version of Ceiling being 228 and not 260!
$tools_dir/grib_set -s table2Version=228,indicatorOfParameter=109 $sample1 $temp
grib_check_key_equals $temp "paramId,shortName,units,name" "260109 ceil m Ceiling"

g2_wmo 260109 "ceil m Ceiling"
g2_wmo 228046 "hcct m Height of convective cloud top"

g2_local 228047 "hwbt0 m Height of zero-degree wet-bulb temperature"
g2_local 228048 "hwbt1 m Height of one-degree wet-bulb temperature"

# Clean up
rm -f $temp
