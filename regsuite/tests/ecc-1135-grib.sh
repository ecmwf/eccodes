#!/bin/sh

# DESCRIPTION: ECC-1135: Add parameters for latitude and longitude for use with unstructured grids

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1135
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,units,name"

g2_wmo()
{
    paramID=$1
    expected=$2
    
    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    
    result=`$tools_dir/grib_get -p discipline,parameterCategory,parameterNumber $temp`
    [ "$result" = "0 191 1" -o "$result" = "0 191 2" ]
}

#########################
# GRIB2 representation
#########################
#      paramId "shortName units name"
g2_wmo 250001 'lat Degree N Latitude'
g2_wmo 250002 'lon Degree E Longitude'
g2_wmo 250003 'tlat Degree N Latitude on T grid'
g2_wmo 250004 'tlon Degree E Longitude on T grid'
g2_wmo 250005 'ulat Degree N Latitude on U grid'
g2_wmo 250006 'ulon Degree E Longitude on U grid'
g2_wmo 250007 'vlat Degree N Latitude on V grid'
g2_wmo 250008 'vlon Degree E Longitude on V grid'
g2_wmo 250009 'wlat Degree N Latitude on W grid'
g2_wmo 250010 'wlon Degree E Longitude on W grid'
g2_wmo 250011 'flat Degree N Latitude on F grid'
g2_wmo 250012 'flon Degree E Longitude on F grid'


rm -f $temp
