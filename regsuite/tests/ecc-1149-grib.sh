#!/bin/sh

# DESCRIPTION: ECC-1149: Fire parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1149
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
    
    result=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
    [ "$result" = "2 4" ]
}

#########################
# GRIB2 representation
#########################
#      paramId 'shortName units name'
g2_wmo 260557 'kbdi Numeric Keetch-Byram drought index'
g2_wmo 260558 'drtmrk Numeric Drought factor (as defined by the Australian forest service)'
g2_wmo 260559 'rosmrk m s**-1 Rate of spread (as defined by the Australian forest service)'
g2_wmo 260560 'fdimrk Numeric Fire danger index (as defined by the Australian forest service)'
g2_wmo 260561 'scnfdr Numeric Spread component (as defined by the U.S Forest Service National Fire-Danger Rating System)'
g2_wmo 260562 'buinfdr Numeric Burning index (as defined by the U.S Forest Service National Fire-Danger Rating System)'
g2_wmo 260563 'icnfdr % Ignition component (as defined by the U.S Forest Service National Fire-Danger Rating System)'
g2_wmo 260564 'ercnfdr J m**-2 Energy release component (as defined by the U.S Forest Service National Fire-Danger Rating System)'


rm -f $temp
