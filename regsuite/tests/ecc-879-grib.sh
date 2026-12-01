#!/bin/sh

# DESCRIPTION: ECC-879: Add WMO GRIB2 definition to S2S ocean parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-879
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempS2SSample=$TMPDIR/temp.test.${my_ID}.s2s.tmpl

sample2=$samples_dir/GRIB2.tmpl

g2_s2s()
{
   paramID=$1
   shortName=$2
   units=$3
   name=$4

   $tools_dir/grib_set -s stepType=avg,paramId=$paramID $tempS2SSample $temp
   res=`$tools_dir/grib_get -p shortName,units,name $temp`
   [ "$res" = "$shortName $units $name" ]
}


#########
$tools_dir/grib_set -s productionStatusOfProcessedData=6 $sample2 $tempS2SSample


g2_s2s 151163 't20d'      'm'   'Depth of 20C isotherm'
g2_s2s 151175 'sav300'    'psu' 'Average sea water practical salinity in the upper 300m'
g2_s2s 151225 'mlotst010' 'm'   'Ocean mixed layer thickness defined by sigma theta 0.01 kg/m3'

## Legacy
$tools_dir/grib_set -s discipline=192,parameterCategory=151,parameterNumber=163 $sample2 $temp
grib_check_key_equals $temp paramId,cfName,cfVarName,shortName,units,name \
   '151163 depth_of_isosurface_of_sea_water_potential_temperature t20d t20d m Depth of 20C isotherm'


rm -f $temp $tempS2SSample
