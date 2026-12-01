#!/bin/sh

# DESCRIPTION: ECC-1626: GRIB2: Mass and water budget parameters for ERA6

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1626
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

    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,stepType=accum,paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]

    result=`$tools_dir/grib_get -p discipline $temp`
    [ "$result" = "0" ]
}

g2_wmo 233014 "tvimad kg m**-2 Time-integrated total column vertically-integrated divergence of mass flux"
g2_wmo 233015 "tvimae kg m**-1 Time-integrated total column vertically-integrated eastward mass flux"
g2_wmo 233016 "tviman kg m**-1 Time-integrated total column vertically-integrated northward mass flux"
g2_wmo 233017 "tviwvd kg m**-2 Time-integrated total column vertically-integrated divergence of water vapour flux"


#Cleanup
rm -f $temp
