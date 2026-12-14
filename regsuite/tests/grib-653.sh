#!/bin/sh

# DESCRIPTION: GRIB-653: MACC GFAS support

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=653
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.${my_ID}.grib1

#
# Stream=gfas, type=ga
#
$tools_dir/grib_set -s \
stream=gfas,type=ga,class=mc,\
P1=0,P2=24,\
stepType=avg,typeOfLevel=surface,\
paramId=210099 \
$sample1 $temp

res=`$tools_dir/grib_get -m $temp`
[ "$res" = "g sfc 20060316 1200 0-24 99.210 mc ga gfas 0001" ]

#
# Stream=gfas, type=gsd
#
$tools_dir/grib_set -s \
stream=gfas,type=gsd,class=mc,\
localDefinitionNumber=24,\
ident=784,instrument=389,channelNumber=missing,\
paramId=210099 \
$sample1 $temp

res=`$tools_dir/grib_get -m $temp`
[ "$res" = "g 20060316 1200 99.210 mc gsd gfas 0001 784 389" ]

###############################
rm -f $temp
