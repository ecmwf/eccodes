#!/bin/sh

# DESCRIPTION: GRIB-873: Encoding of brightness temperatures clbt and csbt

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=873
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
sample2=$samples_dir/GRIB2.tmpl

temp_oper=$TMPDIR/temp.$my_ID.oper.grib
temp_lwda=$TMPDIR/temp.$my_ID.lwda.grib

K0="setLocalDefinition=1,localDefinitionNumber=192,mars.class=od,mars.type=ssd,"
K1="subLocalDefinitionNumber1=24,subLocalDefinitionNumber2=36,"
K2="productDefinitionTemplateNumber=32,NB=1,"
K3="satelliteNumber=57,instrumentType=207,channelNumber=6"

KEYS="${K0}${K1}${K2}${K3}"

${tools_dir}/grib_set -s "$KEYS,stream=oper" $sample2 $temp_oper
${tools_dir}/grib_set -s "$KEYS,stream=lwda" $sample2 $temp_lwda

# OPER
mk=`${tools_dir}/grib_ls -m $temp_oper | grep ^domain | tr -s ' '`
[ "$mk" = "domain date time expver class type stream channel step ident instrument param " ]
md=`${tools_dir}/grib_get -m $temp_oper`
[ "$md" = "g 20070323 1200 0001 od ssd oper 6 0 57 207 130" ]

# LWDA
mk=`${tools_dir}/grib_ls -m $temp_lwda | grep ^domain | tr -s ' '`
[ "$mk" = "domain date time expver class type stream channel anoffset step ident instrument param " ]
md=`${tools_dir}/grib_get -m $temp_lwda`
[ "$md" = "g 20070323 1200 0001 od ssd lwda 6 0 0 57 207 130" ]


rm -f $temp_oper $temp_lwda
