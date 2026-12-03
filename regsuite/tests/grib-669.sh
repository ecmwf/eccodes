#!/bin/sh

# DESCRIPTION: GRIB-669: Missing tables for grib2 local definition 500: obstat

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=669
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

$tools_dir/grib_set -s \
setLocalDefinition=1,localDefinitionNumber=500,\
varno=FF,reportType=TIROS-N,\
observationType=Airep,codeType=RADAR,platform=CHAMP \
\
$sample2 $temp


rm -f $temp
