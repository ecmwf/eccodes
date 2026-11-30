#!/bin/sh

# DESCRIPTION: S2S reforecasts

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=S2S
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
example=${my_data}/example.grib
temp=$TMPDIR/temp.s2s.grib
temp2=$TMPDIR/temp.s2s.2.grib

# Change productionStatusOfProcessedData
# and ensure marsType does not change (GRIB-205, GRIB-476)
input=${my_data}/accum_example.143.128.grib2
${tools_dir}/grib_set -s productionStatusOfProcessedData=6 $input $temp
${tools_dir}/grib_compare -bproductionStatusOfProcessedData $input $temp

${tools_dir}/grib_set -s productionStatusOfProcessedData=7 $temp $temp2
${tools_dir}/grib_compare $input $temp2


# Check MARS step for accum and monthly mean examples
res=`${tools_dir}/grib_get -p mars.step ${my_data}/accum_example.143.128.grib2`
[ "$res" = "24" ]

res=`${tools_dir}/grib_get -p mars.step ${my_data}/avg_example.167.128.grib2`
[ "$res" = "24-48" ]


# Check a normal (non-hindcast) grib2 file
res=`${tools_dir}/grib_get -p isHindcast ${my_data}/real_time_data.grib2`
[ "$res" = "0" ]

# The example grib file was produced by:
#retrieve,
# time=00:00:00,
# date=2013-01-03,
# stream=enfh,
# step=6,
# levtype=sfc,
# expver=1,
# class=od,
# hdate=1993-01-03,
# type=cf,
# param=166.128
#,target=example.grib

PROD_STATUS=6    # 6=S2S, 7=Test
PDTN=60          # 60=point-in-time, 61=interval

testp()
{
   PROD_STATUS=$1
   PDTN=$2
   
   K1="edition=2"
   K2="tablesVersion=11"
   K3="productDefinitionTemplateNumber=$PDTN"
   K4="productionStatusOfProcessedData=$PROD_STATUS"
   K5="modelVersionDate=20130829"
   K6="perturbationNumber=12"
   KEYS="$K1,$K2,$K3,$K4,$K5,$K6"

   ${tools_dir}/grib_set -s $KEYS $example $temp

   res=`${tools_dir}/grib_get -p stream,class,type,date,time,hdate $temp`
   [ "$res" = "enfh s2 cf 20130829 0 19930103" ]
   
   res=`${tools_dir}/grib_get -p isHindcast,modelVersionDate $temp`
   [ "$res" = "1 20130829" ]
   
   res=`${tools_dir}/grib_get -p modelVersionTime $temp`
   [ "$res" = "0" ]
   
   res=`${tools_dir}/grib_get -p mars.number $temp`
   [ "$res" = "12" ]
   
   # Make sure the "parameter" namespace has been defined for S2S
   res=`${tools_dir}/grib_get -n parameter $temp`
   [ "$res" = "ecmf 166 10v m s**-1 10 metre V wind component" ]

}

#for stat in 6 7; do
#  for pdtn in 60 61; do
#    testp $stat $pdtn
#  done
#done

rm -f $temp $temp2

