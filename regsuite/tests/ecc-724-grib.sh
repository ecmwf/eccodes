#!/bin/sh

# DESCRIPTION: ECC-724 Wildfire flux grib2 definitions

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-724
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.$my_ID.grib
sample2=$samples_dir/GRIB2.tmpl

check_g2()
{
   paramID=$1
   what=$2
   expected=$3

   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   result=`$tools_dir/grib_get -p $what $temp`
   [ "$result" = "$expected" ]
}

############################################################
pids="210080
210081
210082
210083
210084
210085
210086
210087
210088
210089
210090
210091
210102
210103
210104
210105
210106
210107
210108
210109
210110
210111
210112
210113
210114
210115
210116
210117
210118
210231
210232
210233
210234
210235
210236
210237
210238
210239
210240
210241
"

for p in $pids; do
    # Check all these parameters have a GRIB2 (local) representation
    check_g2 $p discipline,parameterCategory '192 210'
done

# Clean up
rm -f $temp
