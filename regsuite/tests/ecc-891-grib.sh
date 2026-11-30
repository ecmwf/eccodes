#!/bin/sh

# DESCRIPTION: ECC-891: new level type (o2d) for S2S ocean parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-891
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempS2SSample=$TMPDIR/temp.test.${my_ID}.s2s.tmpl

sample2=$samples_dir/GRIB2.tmpl

#    151219 # Sea surface practical salinity
#    151225 # Ocean mixed layer thickness defined by sigma theta 0.01 kg/m3
# 
#    151163 # Depth of 20C isotherm                 //// local g2   ECC-879
#    151127 # Mean sea water temperature in the upper 300 m  /// OK
#    151175 # Average salinity in the upper 300m    //// local g2   ECC-879
#    151131 # Eastward sea water velocity           //// local g2   ECC-839
#    151132 # Northward sea water velocity          //// local g2   ECC-839
#    151145 # Sea surface height                    //// local g2   ECC-879
#    174098 # Sea-ice thickness                     //// local G2   ECC-839

# paramId = 151219;  2D
# paramId = 151163;  2D
# paramId = 151127;  2D exception!!
# paramId = 151175;  2D exception!!
# paramId = 151131;  2D or 3D
# paramId = 151132;  2D or 3D
# paramId = 151145;  2D
# paramId = 151225;  2D
# paramId = 174098;  2D

params_2d='151219 151163 151127 151175 151145 151225 174098'
# params_2d_or_3d='151132 151131'
params_2d_or_3d=''

for p in $params_2d; do
    # Make data S2S
    #${tools_dir}/grib_set -s productionStatusOfProcessedData=6,paramId=$p $sample2 $temp
    ${tools_dir}/grib_set -s productionStatusOfProcessedData=6 $sample2 $tempS2SSample
    ${tools_dir}/grib_set -s stepType=avg,stepRange=12-16,paramId=$p $tempS2SSample $temp
    grib_check_key_equals $temp mars.levtype o2d
    grib_check_key_equals $temp mars.step '12-16'   # See ECC-1610
    grib_check_key_equals $temp is_ocean2d_param,is_ocean3d_param '1 0'
done

for p in $params_2d_or_3d; do
    # Note: these have scaleFactorOfFirstFixedSurface = MISSING and scaledValueOfFirstFixedSurface = MISSING
    #       so we must set them to 0 for S2S ocean case
    ${tools_dir}/grib_set -s productionStatusOfProcessedData=6,paramId=$p,level=0 $sample2 $temp

    lt=`${tools_dir}/grib_get -p mars.levtype $temp`
    [ "$lt" = "o2d" -o "$lt" = "o3d" ]

    is2d=`${tools_dir}/grib_get -p is_ocean2d_param $temp`
    is3d=`${tools_dir}/grib_get -p is_ocean3d_param $temp`
    [ $is2d -eq 1 -o $is3d -eq 1 ]
done


# Clean up
# ----------
rm -f $temp $tempS2SSample
