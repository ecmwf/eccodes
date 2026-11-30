#!/bin/sh

# DESCRIPTION: ECC-1628: GRIB2: Energy budget parameters for ERA6

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1628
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
    [ "$result" = "0 21" ]
}

g2_wmo 162060 "vithe J m**-2 Total column vertically-integrated enthalpy"
g2_wmo 162061 "vipie J m**-2 Total column vertically-integrated potential + internal energy"
g2_wmo 162059 "vike J m**-2 Total column vertically-integrated kinetic energy"
g2_wmo 162063 "vitoe J m**-2 Total column vertically-integrated total energy"
g2_wmo 162093 "viwe J m**-2 Total column vertically-integrated water enthalpy"

#Cleanup
rm -f $temp
