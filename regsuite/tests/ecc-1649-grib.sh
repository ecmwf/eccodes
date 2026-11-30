#!/bin/sh

# DESCRIPTION: ECC-1649: GRIB2: Add WMO encodings for wave parameters

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1649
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
    
    # may need stepType=accum
    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]

    result=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
    [ "$result" = "10 0" ]
}

g2_wmo 140106 "wdw1 radians Wave directional width of first swell partition"
g2_wmo 140107 "wfw1 dimensionless Wave frequency width of first swell partition"
g2_wmo 140108 "wdw2 radians Wave directional width of second swell partition"
g2_wmo 140109 "wfw2 dimensionless Wave frequency width of second swell partition"
g2_wmo 140110 "wdw3 radians Wave directional width of third swell partition"
g2_wmo 140111 "wfw3 dimensionless Wave frequency width of third swell partition"
g2_wmo 140121 "swh1 m Significant wave height of first swell partition"
g2_wmo 140122 "mwd1 degrees Mean wave direction of first swell partition"
g2_wmo 140123 "mwp1 s Mean wave period of first swell partition"
g2_wmo 140124 "swh2 m Significant wave height of second swell partition"
g2_wmo 140125 "mwd2 degrees Mean wave direction of second swell partition"
g2_wmo 140126 "mwp2 s Mean wave period of second swell partition"
g2_wmo 140127 "swh3 m Significant wave height of third swell partition"
g2_wmo 140128 "mwd3 degrees Mean wave direction of third swell partition"
g2_wmo 140129 "mwp3 s Mean wave period of third swell partition"

# Try one with typeOfWavePeriodInterval
$tools_dir/grib_set -s productDefinitionTemplateNumber=103,paramId=140115 $sample2 $temp
grib_check_key_equals $temp shortName h1214
grib_check_key_equals $temp scaledValueOfLowerWavePeriodLimit 12
grib_check_key_equals $temp scaleFactorOfLowerWavePeriodLimit 0


# Cleanup
rm -f $temp
