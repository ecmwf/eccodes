#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: ECC-1224: CAMS parameters for Cy48R1

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-1224
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,units,name"

g2_wmo()
{
    regsuite_next || return 0
    paramID=$1
    expected=$2
    
    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    result=`$tools_dir/grib_get -p discipline $temp`
    [ "$result" = "0" -o "$result" = "4" ]
}

g2_ecmf()
{
    regsuite_next || return 0
    paramID=$1
    expected=$2
    
    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]
    grib_check_key_equals $temp localTablesVersion 1
    result=`$tools_dir/grib_get -p discipline $temp`
    [ "$result" = "0" -o "$result" = "4" ]
}

#      paramId 'shortName units name'
g2_ecmf 215212 "aersrcsoab kg m**-2 s**-1 Source/gain of biogenic secondary organic aerosol"
g2_ecmf 215217 "aerngtsoab kg m**-2 s**-1 Negative fixer of biogenic secondary organic aerosol"
g2_ecmf 215219 "aersrcsoaa kg m**-2 s**-1 Source/gain of anthropogenic secondary organic aerosol"
g2_ecmf 215224 "aerngtsoaa kg m**-2 s**-1 Negative fixer of anthropogenic secondary organic aerosol"
g2_ecmf 217231 "VOCA kg kg**-1 Anthropogenic volatile organic compounds mass mixing ratio"
g2_ecmf 217232 "VOCBB kg kg**-1 Biomass burning volatile organic compounds mass mixing ratio"
g2_ecmf 218231 "tc_VOCA kg m**-2 Column integrated mass density of Anthropogenic volatile organic compounds"
g2_ecmf 218232 "tc_VOCBB kg m**-2 Column integrated mass density of Biomass burning volatile organic compounds"
g2_ecmf 219232 "e_VOCBB kg m**-2 s**-1 Atmosphere emission mass flux of Biomass burning volatile organic compounds"
g2_ecmf 221231 "dv_VOCA m s**-1 Dry deposition velocity of Anthropogenic volatile organic compounds"
g2_ecmf 228105 "sif740 10**-6 W m**-2 sr**-1 m**-1 Solar induced Chlorophyll fluorescence at 740nm"
g2_ecmf 228106 "sif755 10**-6 W m**-2 sr**-1 m**-1 Solar induced Chlorophyll fluorescence at 755nm"
g2_ecmf 228107 "sif771 10**-6 W m**-2 sr**-1 m**-1 Solar induced Chlorophyll fluorescence at 771nm"
g2_ecmf 228108 "sif757 10**-6 W m**-2 sr**-1 m**-1 Solar induced Chlorophyll fluorescence at 757nm"
g2_ecmf 221232 "dv_VOCBB m s**-1 Dry deposition velocity of Biomass burning volatile organic compounds"
g2_ecmf 219231 "e_VOCA kg m**-2 s**-1 Atmosphere emission mass flux of Anthropogenic volatile organic compounds"


#      paramId 'shortName units name'
g2_wmo 210252 "aermr19 kg kg**-1 Biogenic secondary organic aerosol mass mixing ratio"
g2_wmo 210253 "aermr20 kg kg**-1 Anthropogenic secondary organic aerosol mass mixing ratio"
g2_wmo 211252 "aermr19diff kg kg**-1 Biogenic secondary organic aerosol mass mixing ratio increment"
g2_wmo 211253 "aermr20diff kg kg**-1 Anthropogenic secondary organic aerosol mass mixing ratio increment"
g2_wmo 215213 "aerddpsoab kg m**-2 s**-1 Dry deposition of biogenic secondary organic aerosol"
g2_wmo 215214 "aersdmsoab kg m**-2 s**-1 Sedimentation of biogenic secondary organic aerosol"
g2_wmo 215215 "aerwdlsoab kg m**-2 s**-1 Wet deposition of biogenic secondary organic aerosol by large-scale precipitation"
g2_wmo 215216 "aerwdcsoab kg m**-2 s**-1 Wet deposition of biogenic secondary organic aerosol by convective precipitation"
g2_wmo 215218 "aermsssoab kg m**-2 Vertically integrated mass of biogenic secondary organic aerosol"
g2_wmo 215220 "aerddpsoaa kg m**-2 s**-1 Dry deposition of anthropogenic secondary organic aerosol"
g2_wmo 215221 "aersdmsoaa kg m**-2 s**-1 Sedimentation of anthropogenic secondary organic aerosol"
g2_wmo 215222 "aerwdlsoaa kg m**-2 s**-1 Wet deposition of anthropogenic secondary organic aerosol by large-scale precipitation"
g2_wmo 215223 "aerwdcsoaa kg m**-2 s**-1 Wet deposition of anthropogenic secondary organic aerosol by convective precipitation"
g2_wmo 215225 "aermsssoaa kg m**-2 Vertically integrated mass of anthropogenic secondary organic aerosol"
g2_wmo 215226 "soaod550 dimensionless Secondary organic aerosol optical depth at 550 nm"
g2_wmo 217222 "AROO2 kg kg**-1 Aromatic peroxy radical mass mixing ratio"
g2_wmo 217223 "C2H2 kg kg**-1 Ethyne mass mixing ratio"
g2_wmo 217224 "CH3CN kg kg**-1 Acetonitrile mass mixing ratio"
g2_wmo 217225 "CH3O2NO2 kg kg**-1 Methyl peroxy nitrate mass mixing ratio"
g2_wmo 217226 "HCN kg kg**-1 Hydrogen cyanide mass mixing ratio"
g2_wmo 217227 "HPALD1 kg kg**-1 Hydroperoxy aldehydes type 1 mass mixing ratio"
g2_wmo 217228 "HPALD kg kg**-1 Hydroperoxy aldehydes type 2 mass mixing ratio"
g2_wmo 217229 "ISOPBO2 kg kg**-1 Isoprene peroxy type B mass mixing ratio"
g2_wmo 217230 "ISOPDO2 kg kg**-1 Isoprene peroxy type D mass mixing ratio"
g2_wmo 218222 "tc_AROO2 kg m**-2 Column integrated mass density of Aromatic peroxy radical"
g2_wmo 218223 "tc_C2H2 kg m**-2 Column integrated mass density of Ethyne"
g2_wmo 218224 "tc_CH3CN kg m**-2 Column integrated mass density of Acetonitrile"
g2_wmo 218225 "tc_CH3O2NO2 kg m**-2 Column integrated mass density of Methyl peroxy nitrate"
g2_wmo 218226 "tc_HCN kg m**-2 Column integrated mass density of Hydrogen cyanide"
g2_wmo 218227 "tc_HPALD1 kg m**-2 Column integrated mass density of Hydroperoxy aldehydes type 1"
g2_wmo 218228 "tc_HPALD2 kg m**-2 Column integrated mass density of Hydroperoxy aldehydes type 2"
g2_wmo 218229 "tc_ISOPBO2 kg m**-2 Column integrated mass density of Isoprene peroxy type B"
g2_wmo 218230 "tc_ISOPDO2 kg m**-2 Column integrated mass density of Isoprene peroxy type D"
g2_wmo 219222 "e_AROO2 kg m**-2 s**-1 Atmosphere emission mass flux of Aromatic peroxy radical"
g2_wmo 219223 "e_C2H2 kg m**-2 s**-1 Atmosphere emission mass flux of Ethyne"
g2_wmo 219224 "e_CH3CN kg m**-2 s**-1 Atmosphere emission mass flux of Acetonitrile"
g2_wmo 219225 "e_CH3O2NO2 kg m**-2 s**-1 Atmosphere emission mass flux of Methyl peroxy nitrate"
g2_wmo 219226 "e_HCN kg m**-2 s**-1 Atmosphere emission mass flux of Hydrogen cyanide"
g2_wmo 219227 "e_HPALD1 kg m**-2 s**-1 Atmosphere emission mass flux of Hydroperoxy aldehydes type 1"
g2_wmo 219228 "e_HPALD2 kg m**-2 s**-1 Atmosphere emission mass flux of Hydroperoxy aldehydes type 2"
g2_wmo 219229 "e_ISOPBO2 kg m**-2 s**-1 Atmosphere emission mass flux of Isoprene peroxy type B"
g2_wmo 219230 "e_ISOPDO2 kg m**-2 s**-1 Atmosphere emission mass flux of Isoprene peroxy type D"
g2_wmo 221222 "dv_AROO2 m s**-1 Dry deposition velocity of Aromatic peroxy radical"
g2_wmo 221223 "dv_C2H2 m s**-1 Dry deposition velocity of Ethyne"
g2_wmo 221224 "dv_CH3CN m s**-1 Dry deposition velocity of Acetonitrile"
g2_wmo 221225 "dv_CH3O2NO2 m s**-1 Dry deposition velocity of Methyl peroxy nitrate"
g2_wmo 221226 "dv_HCN m s**-1 Dry deposition velocity of Hydrogen cyanide"
g2_wmo 221227 "dv_HPALD1 m s**-1 Dry deposition velocity of Hydroperoxy aldehydes type 1"
g2_wmo 221228 "dv_HPALD2 m s**-1 Dry deposition velocity of Hydroperoxy aldehydes type 2"
g2_wmo 221229 "dv_ISOPBO2 m s**-1 Dry deposition velocity of Isoprene peroxy type B"
g2_wmo 221230 "dv_ISOPDO2 m s**-1 Dry deposition velocity of Isoprene peroxy type D"

########## source sink
g2_wmo 210170 "VSO2 kg kg**-1 Volcanic sulfur dioxide mass mixing ratio"
g2_wmo 211170 "VSO2diff kg kg**-1 Volcanic sulfur dioxide mass mixing ratio increment"
g2_wmo 218221 "tc_VSO2 kg m**-2 Column integrated mass density of Volcanic sulfur dioxide"
g2_wmo 219221 "e_VSO2 kg m**-2 s**-1 Atmosphere emission mass flux of Volcanic sulfur dioxide"
g2_wmo 228104 "e_WLCH4 kg m**-2 s**-1 Atmosphere emission mass flux of Methane from Wetlands"
g2_wmo 221221 "dv_VSO2 m s**-1 Dry deposition velocity of Volcanic sulfur dioxide"


rm -f $temp
