#!/bin/sh

# DESCRIPTION: ECC-1213: New and updated parameters for CARRA/CERRA bunch3

# Always source the include script
. ./include
set -u
# Point to where the data is to be found and the reference files
my_ID=ECC-1213
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempUerraSample=$TMPDIR/temp.test.${my_ID}.uerra.tmpl

sample2=$samples_dir/GRIB2.tmpl
KEYS="shortName,units,name"

g2_uerra()
{
    paramID=$1
    expected=$2

    $tools_dir/grib_set -s paramId=$paramID $tempUerraSample $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$result" = "$expected" ]

    disc=`$tools_dir/grib_get -p discipline $temp`
    [ "$disc" = "0" -o "$disc" = "2" -o "$disc" = "10" ]
}

g2_wmo()
{
    paramID=$1
    expected=$2

    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    
    result=`$tools_dir/grib_get -p discipline $temp`
    [ "$result" = "0" -o "$result" = "2" -o "$result" = "10" ]
}

g2_ecmf()
{
    paramID=$1
    expected=$2
    
    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    grib_check_key_equals $temp localTablesVersion 1
}

# -----------------------------------------------------
# Create a UERRA sample
$tools_dir/grib_set -s productionStatusOfProcessedData=8 $sample2 $tempUerraSample


# UERRA parameters
g2_uerra 260650 "sitd m Snow on ice total depth"
g2_uerra 260649 "sist K Sea ice surface temperature"


# ECMWF local parameters
g2_ecmf 235072 "tisef kg m**-2 Time integral of snow evaporation flux"
g2_ecmf 260651 "srlh m Surface roughness length for heat"

# WMO parameters
g2_wmo 260648 "fog % Fog"
g2_wmo 260646 "10efg m s**-1 10 metre eastward wind gust since previous post-processing"
g2_wmo 260647 "10nfg m s**-1 10 metre northward wind gust since previous post-processing"
g2_wmo 235073 "tietrf kg m**-2 Time integral of evapotranspiration flux"


rm -f $temp $tempUerraSample
