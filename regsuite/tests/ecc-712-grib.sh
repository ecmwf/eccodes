#!/bin/sh

# DESCRIPTION: ECC-712: Update definitions of ocean parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-712
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
KEYS="shortName,cfVarName,units,name"

test_g1()
{
   paramID=$1
   expected=$2

   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   res=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$res" = "$expected" ]
}
test_g2()
{
   paramID=$1
   expected=$2

   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   res=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$res" = "$expected" ]
}
test_g12()
{
    paramID=$1
    expected=$2
    test_g1 $paramID "$expected"
    test_g2 $paramID "$expected"
}

test_uerra()
{
   paramID=$1
   expected=$2

   $tools_dir/grib_set -s paramId=$paramID $tempUerraSample $temp
   res=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$res" = "$expected" ]
}
test_s2s()
{
   paramID=$1
   expected=$2

   $tools_dir/grib_set -s stepType=avg,paramId=$paramID $tempS2SSample $temp
   res=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$res" = "$expected" ]
}


tempUerraSample=$TMPDIR/temp.test.${my_ID}.uerra.tmpl
tempS2SSample=$TMPDIR/temp.test.${my_ID}.s2s.tmpl

# Create the samples
$tools_dir/grib_set -s productionStatusOfProcessedData=8 $sample2 $tempUerraSample
$tools_dir/grib_set -s productionStatusOfProcessedData=6 $sample2 $tempS2SSample


# UERRA and S2S
test_uerra 174098 "sithick sithick m Sea-ice thickness"
test_s2s   174098 "sithick sithick m Sea-ice thickness"
test_s2s   151163 "t20d t20d m Depth of 20C isotherm"
test_s2s   151145 "zos zos m Sea surface height"

test_g1  174098 "sithick sithick m Sea-ice thickness"
test_g12 31     "ci siconc (0 - 1) Sea ice area fraction"
test_g1  174097 "sisnthick sisnthick m Sea ice snow thickness"

test_g12 151147 "stfbarot stfbarot m**3 s**-1 Ocean barotropic stream function"

# test_g12 151130 "so so psu Sea water practical salinity"
#test_g12 151129 "thetao thetao deg C Sea water potential temperature"
#test_g12 151138 "sigmat sigmat kg m**-3 Sea water sigma theta"
#test_g12 151132 "ocv von m s**-1 Northward surface sea water velocity"
test_g1 151131 "ocu uoe m s**-1 Eastward surface sea water velocity"
#test_g12 151133 "wo wo m s**-1 Upward sea water velocity"

rm -f $temp $tempUerraSample $tempS2SSample
