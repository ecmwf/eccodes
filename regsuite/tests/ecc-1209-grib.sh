#!/bin/sh

# DESCRIPTION: ECC-1209: New and updated parameters for CARRA/CERRA

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1209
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
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,stepType=accum,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    
    result=`$tools_dir/grib_get -p discipline $temp`
    [ "$result" = "0" -o "$result" = "2" ]
}

#########################
# GRIB2 representation
#########################
#      paramId 'shortName units name'
g2_wmo 235019 "tislhef J m**-2 Time integral of surface latent heat evaporation flux"
g2_wmo 235071 "tislhsf J m**-2 Time integral of surface latent heat sublimation flux"
g2_wmo 260644 "vsi m**3 m**-3 Volumetric soil ice"
g2_wmo 260645 "titspf kg m**-2 Time integral of total solid precipitation flux"


rm -f $temp
