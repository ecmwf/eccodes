#!/bin/sh

# DESCRIPTION: ECC-1061: GRIB2: new paramIds for UTCI and MRT

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1061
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
    #echo "g2_wmo $paramID ..."
    
    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    
    result=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
    [ "$result" = "20 0" ]
}

#########################
# GRIB2 representation
#########################
#      paramId "shortName units name"
g2_wmo 261001  "utci K Universal thermal climate index"
g2_wmo 261002  "mrt K Mean radiant temperature"


rm -f $temp
