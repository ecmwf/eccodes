#!/bin/sh

# DESCRIPTION: ECC-890: CAMS GRIB codes required for 46r1 CAMS o-suite

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-890
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$this_test.grib

KEYS="shortName,units,name"

g1_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   info=`$tools_dir/grib_get -M -p $KEYS $temp`
   [ "$info" = "$expected" ]

   t2v=`echo $paramID | cut -c 1-3`
   iop=`echo $paramID | cut -c 4-6`
   $tools_dir/grib_set -s table2Version=$t2v,indicatorOfParameter=$iop $sample1 $temp
   grib_check_key_equals $temp paramId $paramID
}
g2_local_new()
{
    # We no longer use discipline=192 way
    # Now we set localTablesVersion=1 and extra code in Common Table C-14
    paramID=$1
    expected=$2
    #echo "g2_local_new $paramID ..."

    $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
    result=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$expected" = "$result" ]

    # grib_check_key_equals $temp 'localTablesVersion,productDefinitionTemplateNumber' '1 48'
    grib_check_key_equals $temp 'localTablesVersion' '1'

    # Either local code in C-14 should be in Reserved range
    # Or     parameterNumber is in Reserved range
    atype_is_local=0
    pnum_is_local=0
    atype=`$tools_dir/grib_get -M -p aerosolType $temp`
    if [ $atype -ge 0 -a $atype -gt 62300 ]; then atype_is_local=1; fi
    
    pnum=`$tools_dir/grib_get -M -p parameterNumber $temp`
    if [ $pnum -gt 191 ]; then pnum_is_local=1; fi
    
    [ $atype_is_local -o $pnum_is_local ]

}
g2_wmo()
{
    paramID=$1
    expected=$2
    #echo "g2_wmo $paramID ..."

    # Ensure we do not use the ECMWF local codes. Change centre
    $tools_dir/grib_set -s centre=255,paramId=$paramID $sample2 $temp
    paramId=`$tools_dir/grib_get -M -p $KEYS $temp`
    [ "$paramId" = "$expected" ]

    # grib_check_key_equals $temp 'localTablesVersion,productDefinitionTemplateNumber' '0 48'
    grib_check_key_equals $temp 'localTablesVersion' '0'

    # Local code in C-14 should NOT be in Reserved range
    atype=`$tools_dir/grib_get -M -p aerosolType $temp`
    [ $atype -ge 0 -a $atype -le 62300 ]
}


#########################
# GRIB2 representation
#########################
# funct      paramId "shortName units name"
g2_wmo       210249 "aermr18 kg kg**-1 Ammonium aerosol mass mixing ratio"
g2_wmo       215206 "aerddpam kg m**-2 s**-1 Dry deposition of ammonium aerosol"
g2_wmo       215207 "aersdmam kg m**-2 s**-1 Sedimentation of ammonium aerosol"
g2_wmo       215208 "aerwdlam kg m**-2 s**-1 Wet deposition of ammonium aerosol by large-scale precipitation"
g2_wmo       215209 "aerwdcam kg m**-2 s**-1 Wet deposition of ammonium aerosol by convective precipitation"
g2_wmo       215211 "aermssam kg m**-2 Vertically integrated mass of ammonium aerosol"
g2_wmo       210251 "amaod550 dimensionless Ammonium aerosol optical depth at 550 nm"
g2_wmo       210250 "niaod550 dimensionless Nitrate aerosol optical depth at 550 nm"


g2_local_new 210247 "aermr16 kg kg**-1 Nitrate fine mode aerosol mass mixing ratio"
g2_local_new 210248 "aermr17 kg kg**-1 Nitrate coarse mode aerosol mass mixing ratio"
g2_local_new 215189 "aersrcnif kg m**-2 s**-1 Source/gain of fine-mode nitrate aerosol"
g2_local_new 215191 "aerddpnif kg m**-2 s**-1 Dry deposition of fine-mode nitrate aerosol"
g2_local_new 215193 "aersdmnif kg m**-2 s**-1 Sedimentation of fine-mode nitrate aerosol"
g2_local_new 215195 "aerwdlnif kg m**-2 s**-1 Wet deposition of fine-mode nitrate aerosol by large-scale precipitation"
g2_local_new 215197 "aerwdcnif kg m**-2 s**-1 Wet deposition of fine-mode nitrate aerosol by convective precipitation"
g2_local_new 215199 "aerngtnif kg m**-2 s**-1 Negative fixer of fine-mode nitrate aerosol"

g2_local_new 215190 "aersrcnic kg m**-2 s**-1 Source/gain of coarse-mode nitrate aerosol"
g2_local_new 215192 "aerddpnic kg m**-2 s**-1 Dry deposition of coarse-mode nitrate aerosol"
g2_local_new 215194 "aersdmnic kg m**-2 s**-1 Sedimentation of coarse-mode nitrate aerosol"
g2_local_new 215196 "aerwdlnic kg m**-2 s**-1 Wet deposition of coarse-mode nitrate aerosol by large-scale precipitation"
g2_local_new 215198 "aerwdcnic kg m**-2 s**-1 Wet deposition of coarse-mode nitrate aerosol by convective precipitation"
g2_local_new 215200 "aerngtnic kg m**-2 s**-1 Negative fixer of coarse-mode nitrate aerosol"
g2_local_new 215205 "aersrcam kg m**-2 s**-1 Source/gain of ammonium aerosol"
g2_local_new 215210 "aerngtam kg m**-2 s**-1 Negative fixer of ammonium aerosol"
g2_local_new 215201 "aermssnif kg m**-2 Vertically integrated mass of fine-mode nitrate aerosol"
g2_local_new 215202 "aermssnic kg m**-2 Vertically integrated mass of coarse-mode nitrate aerosol"
g2_local_new 215203 "aerodnif dimensionless Fine-mode nitrate aerosol optical depth at 550 nm"
g2_local_new 215204 "aerodnic dimensionless Coarse-mode nitrate aerosol optical depth at 550 nm"

#########################
# GRIB1 representation
#########################
# funct   paramId "shortName units name"
g1_local  210247  "aermr16 kg kg**-1 Nitrate fine mode aerosol mass mixing ratio"
g1_local  215189  "aersrcnif kg m**-2 s**-1 Source/gain of fine-mode nitrate aerosol"
g1_local  215191  "aerddpnif kg m**-2 s**-1 Dry deposition of fine-mode nitrate aerosol"
g1_local  215193  "aersdmnif kg m**-2 s**-1 Sedimentation of fine-mode nitrate aerosol"
g1_local  215195  "aerwdlnif kg m**-2 s**-1 Wet deposition of fine-mode nitrate aerosol by large-scale precipitation"
g1_local  215197  "aerwdcnif kg m**-2 s**-1 Wet deposition of fine-mode nitrate aerosol by convective precipitation"
g1_local  215199  "aerngtnif kg m**-2 s**-1 Negative fixer of fine-mode nitrate aerosol"
g1_local  215201  "aermssnif kg m**-2 Vertically integrated mass of fine-mode nitrate aerosol"
g1_local  215203  "aerodnif dimensionless Fine-mode nitrate aerosol optical depth at 550 nm"
g1_local  210248  "aermr17 kg kg**-1 Nitrate coarse mode aerosol mass mixing ratio"
g1_local  215190  "aersrcnic kg m**-2 s**-1 Source/gain of coarse-mode nitrate aerosol"
g1_local  215192  "aerddpnic kg m**-2 s**-1 Dry deposition of coarse-mode nitrate aerosol"
g1_local  215194  "aersdmnic kg m**-2 s**-1 Sedimentation of coarse-mode nitrate aerosol"
g1_local  215196  "aerwdlnic kg m**-2 s**-1 Wet deposition of coarse-mode nitrate aerosol by large-scale precipitation"
g1_local  215198  "aerwdcnic kg m**-2 s**-1 Wet deposition of coarse-mode nitrate aerosol by convective precipitation"
g1_local  215200  "aerngtnic kg m**-2 s**-1 Negative fixer of coarse-mode nitrate aerosol"
g1_local  215202  "aermssnic kg m**-2 Vertically integrated mass of coarse-mode nitrate aerosol"
g1_local  215204  "aerodnic dimensionless Coarse-mode nitrate aerosol optical depth at 550 nm"
g1_local  210249  "aermr18 kg kg**-1 Ammonium aerosol mass mixing ratio"
g1_local  215205  "aersrcam kg m**-2 s**-1 Source/gain of ammonium aerosol"
g1_local  215206  "aerddpam kg m**-2 s**-1 Dry deposition of ammonium aerosol"
g1_local  215207  "aersdmam kg m**-2 s**-1 Sedimentation of ammonium aerosol"
g1_local  215208  "aerwdlam kg m**-2 s**-1 Wet deposition of ammonium aerosol by large-scale precipitation"
g1_local  215209  "aerwdcam kg m**-2 s**-1 Wet deposition of ammonium aerosol by convective precipitation"
g1_local  215210  "aerngtam kg m**-2 s**-1 Negative fixer of ammonium aerosol"
g1_local  215211  "aermssam kg m**-2 Vertically integrated mass of ammonium aerosol"
g1_local  210251  "amaod550 dimensionless Ammonium aerosol optical depth at 550 nm"
g1_local  210250  "niaod550 dimensionless Nitrate aerosol optical depth at 550 nm"



# Clean up
rm -f $temp
