#!/bin/sh

# DESCRIPTION: ECC-1313: GRIB2: Add/update parameters needed for Copernicus flood project

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1313
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl
sampleH=$TMPDIR/temp.sample.hydro.${my_ID}

$tools_dir/grib_set -s tablesVersion=19,setLocalDefinition=1,class=ce,stream=efas $sample2 $sampleH


KEYS="shortName,units,name"

g2_hydro()
{
    paramID=$1
    stepType=$2
    expected=$3
    
    $tools_dir/grib_set -s stepType=$stepType,paramId=$paramID $sampleH $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    result=`$tools_dir/grib_get -p discipline $temp`
    [ "$result" = "0" -o "$result" = "2" ]
}


g2_wmo()
{
    paramID=$1
    stepType=$2
    expected=$3
    
    $tools_dir/grib_set -s stepType=$stepType,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s stepType=$stepType,centre=255,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    result=`$tools_dir/grib_get -p discipline $temp`
    [ "$result" = "0" -o "$result" = "2" ]
}

# ---------------------------------------------
#      pid    stepType 'shortName units name'
g2_wmo 260433 instant  'etr kg m**-2 s**-1 Evapotranspiration rate'
g2_wmo 260436 instant  'petr kg m**-2 s**-1 Potential evapotranspiration rate'
g2_wmo 260443 instant  'rorwe kg m**-2 s**-1 Runoff rate water equivalent (surface plus subsurface)'
g2_wmo 260475 instant  'smr kg m**-2 s**-1 Snow melt rate'

# Deprecated - See ECC-1751
# g2_wmo 260472 avg      'avg_sd24 kg m**-2 Time-mean snow depth water equivalent'
# g2_wmo 260473 avg      'avg_skt24 K Time-mean skin temperature'
# g2_wmo 260440 avg      'avg_swv24 m**3 m**-3 Time-mean volumetric soil moisture'
# g2_wmo 260476 accum    'acc_smr24 kg m**-2 Time-integrated snow melt rate in the last 24h'
# g2_wmo 260445 avg      'avg_rod24 kg m**-2 s**-1 Time-mean water runoff and drainage rate in the last 24h'
# g2_wmo 260437 accum    'acc_pet24 kg m**-2 Time-integrated potential evapotranspiration rate in the last 24h'
# g2_wmo 260438 avg      'avg_pet24 kg m**-2 s**-1 Time-mean potential evapotranspiration rate in the last 24h'
# g2_wmo 260435 avg      'avg_et24 kg m**-2 s**-1 Time-mean evapotranspiration rate in the last 24h'
# g2_wmo 260444 accum    'acc_rod24 kg m**-2 Time-integrated water runoff and drainage rate in the last 24h'

# Hydro ( made legacy - see ECC-1751 )
# g2_hydro 260434 accum 'acc_et24 kg m**-2 Time-integrated evapotranspiration rate in the last 24h'
# g2_hydro 260477 avg   'avg_smr24 kg m**-2 s**-1 Time-mean snow melt rate in the last 24h'
# g2_hydro 260441 avg   'avg_tp24 kg m**-2 s**-1 Time-mean total precipitation rate'


rm -f $temp $sampleH

