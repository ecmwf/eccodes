#!/bin/sh

# DESCRIPTION: GRIB-676 Accum Freezing Rain

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=676
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$my_ID.grib

KEYS="paramId,shortName,units,name"

testp()
{
   paramID=$1
   expected=$2
   
   # GRIB edition 1 only
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   r=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$r" = "$expected" ]
 
}

testp 228216 "228216 fzra m Accumulated freezing rain"
testp 230216 "230216 fzravar m Accumulated freezing rain (variable resolution)"

rm -f $temp
