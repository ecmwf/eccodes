#!/bin/sh

# DESCRIPTION: GRIB-812: WMO grib2 codings for Haines Index and Apparent temperature

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=812
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp_sample=$TMPDIR/temp.sample.$my_ID.grib2
temp=$TMPDIR/temp.$my_ID.grib2

KEYS="shortName,units,name"

g2_wmo()
{
   paramID=$1
   expected=$2

   # Test with non-ECMWF grib2 sample
   $tools_dir/grib_set -s paramId=$paramID $temp_sample $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}

$tools_dir/grib_set -s centre=255 $sample2 $temp_sample

g2_wmo  260255  "aptmp K Apparent temperature"
g2_wmo  260256  "hindex Numeric Haines Index"

# NOAA Local grib2 codings
input1=$my_data/kwbc.gfs_sunsd.grib2
input2=$my_data/kwbc.gfs_vrate.grib2
grib_check_key_equals $input1 "paramId,shortName,units,name" "7001292 SUNSD s Sunshine Duration"
grib_check_key_equals $input2 "paramId,shortName,units,name" "7001353 VRATE m**2 s**-1 Ventilation Rate"

# Clean up
rm -f $temp $temp_sample
