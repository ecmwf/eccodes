#!/bin/sh

# DESCRIPTION: Add local definition to support LAMs (include model and domain)

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-274
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

input1=$my_data/COSMO/lfff03000000p.no_data     # pl
input2=$my_data/COSMO/lfff03000000.no_data      # sfc
input3=$my_data/WAVE/wam.out.48_greece
input4=$my_data/WAVE/wam.out.48_saronicos
sample1=$TMPDIR/sample1.tmp
sample2=$TMPDIR/sample2.tmp
final=$TMPDIR/final.tmp

#
# General test scheme:
#  Remove local definition and set centre to Athens and subcentre to ECMWF (so it can use ECMWF's local definition 40)
#

# Balkans
###################
#$tools_dir/grib_set -s centre=96,subCentre=98,deleteLocalDefinition=1 $input1 $sample1
$tools_dir/grib_set -s deleteLocalDefinition=1 $input1 $sample1
$tools_dir/grib_set -s centre=96,subCentre=98,setLocalDefinition=1,localDefinitionNumber=40 $sample1 $sample2
$tools_dir/grib_set -s class=gr,domain=b,model=cosmo $sample2 $final

result=`$tools_dir/grib_get -wcount=1 -p localUsePresent,model:s,domain:s $final`
[ "$result" = "1 cosmo b" ]

# Mediterranean
###################
$tools_dir/grib_set -s deleteLocalDefinition=1 $input2 $sample1
$tools_dir/grib_set -s centre=96,subCentre=98,setLocalDefinition=1,localDefinitionNumber=40 $sample1 $sample2
$tools_dir/grib_set -s class=gr,domain=m,model=cosmo $sample2 $final

result=`$tools_dir/grib_get -wcount=5 -p localUsePresent,model:s,domain:s $final`
[ "$result" = "1 cosmo m" ]

# WAVE hellas
##################
$tools_dir/grib_set -s deleteLocalDefinition=1 $input3 $sample1
$tools_dir/grib_set -s centre=96,subCentre=98,setLocalDefinition=1,localDefinitionNumber=40 $sample1 $sample2
$tools_dir/grib_set -s class=gr,domain=h,model=wam $sample2 $final

result=`$tools_dir/grib_get -wcount=2 -p localUsePresent,model:s,domain:s $final`
[ "$result" = "1 wam h" ]

# WAVE Saronikos
####################
$tools_dir/grib_set -s deleteLocalDefinition=1 $input4 $sample1
$tools_dir/grib_set -s centre=96,subCentre=98,setLocalDefinition=1,localDefinitionNumber=40 $sample1 $sample2
$tools_dir/grib_set -s class=gr,domain=s,model=wam $sample2 $final

result=`$tools_dir/grib_get -wcount=2 -p localUsePresent,model:s,domain:s $final`
[ "$result" = "1 wam s" ]

###############################################
rm -f $sample1 $sample2 $final

