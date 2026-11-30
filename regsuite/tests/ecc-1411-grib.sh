#!/bin/sh

# DESCRIPTION: ECC-1411 GRIB: Add CAMS physical quantities
# DISABLED: fails since MTG2

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1411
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
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    result=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
    [ "$result" = "0 20" ]
}

g2_ecmf()
{
    paramID=$1
    expected=$2

    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
}

g2_wmo 450000 "aer_ndens m**-3 Aerosol number density"

g2_ecmf 409000 "vm_tc_vol_mixrat mol mol**-1 Volume-mean total column mixing ratio"
g2_ecmf 451000 "aer_negfix_mflx kg m**-2 s**-1 Aerosol negative fixer mass flux"
g2_ecmf 452000 "aer_sink_mflx kg m**-2 s**-1 Aerosol sink/loss mass flux"
g2_ecmf 453000 "aer_src_mflx kg m**-2 s**-1 Aerosol source/gain mass flux"

g2_wmo 400000 "mdens kg m**-3 Mass density"
g2_wmo 401000 "tcvimd kg m**-2 Total column vertically-integrated mass density"
g2_wmo 402000 "mass_mixrat kg kg**-1 Mass mixing ratio"
# g2_wmo 403000 "emi_mflx kg m**-2 s**-1 Emission mass flux"
g2_wmo 404000 "drydep_vel m s**-1 Dry deposition velocity"
g2_wmo 405000 "wetdep_mflx kg m**-2 s**-1 Wet deposition mass flux"
g2_wmo 406000 "drydep_mflx kg m**-2 s**-1 Dry deposition mass flux"
g2_wmo 407000 "sed_mflx kg m**-2 s**-1 Sedimentation mass flux"
g2_wmo 408000 "vol_mixrat mol mol**-1 Volume mixing ratio"
g2_wmo 410000 "wetdep_mflx_lsp kg m**-2 s**-1 Wet deposition mass flux by large-scale precipitation"
g2_wmo 411000 "wetdep_mflx_cp kg m**-2 s**-1 Wet deposition mass flux by convective precipitation"


rm -f $temp
