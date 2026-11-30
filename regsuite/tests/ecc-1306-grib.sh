#!/bin/sh

# DESCRIPTION: ECC-1306: GRIB2: Add new dry and wet deposition mass fluxes needed for CAMS 48r1

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1306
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
    $tools_dir/grib_set -s stepType=accum,centre=255,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    result=`$tools_dir/grib_get -p discipline,parameterCategory,is_chemical $temp`
    [ "$result" = "0 20 1" ]
}

g2_ecmf()
{
    paramID=$1
    expected=$2
    
    $tools_dir/grib_set -s stepType=accum,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    grib_check_key_equals $temp localTablesVersion 1

    result=`$tools_dir/grib_get -p discipline,parameterCategory,is_chemical $temp`
    [ "$result" = "0 20 1" ]
}

# Dry deposition flux 222xxx
# ---------------------------
#      paramId 'shortName units name'
g2_ecmf 222024 'acc_dry_depm_O3S kg m**-2 Time-integrated dry deposition mass flux of Ozone (stratospheric)'
g2_wmo  222031 'acc_dry_depm_NO2 kg m**-2 Time-integrated dry deposition mass flux of Nitrogen dioxide'

# Wet deposition flux 223xxx
# ---------------------------
#      paramId 'shortName units name'
g2_wmo 223031  'acc_wet_depm_NO2 kg m**-2 Time-integrated wet deposition mass flux of Nitrogen dioxide'
g2_ecmf 223051 'acc_wet_depm_NO3_A kg m**-2 Time-integrated wet deposition mass flux of Nitrate'

g2_wmo 223161  'acc_wet_depm_ISOPOOH kg m**-2 Time-integrated wet deposition mass flux of all hydroxy-peroxides products of the reaction of hydroxy-isoprene adducts with O2'
g2_wmo 223052  'acc_wet_depm_CH3COCH3 kg m**-2 Time-integrated wet deposition mass flux of Acetone'


rm -f $temp
