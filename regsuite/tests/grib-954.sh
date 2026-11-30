#!/bin/sh

# DESCRIPTION: GRIB-954: JRA55: MARS keys for class=j5 stream=moda

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=954
this_test=GRIB-$my_ID
my_data=${data_dir}/GRIB-460
my_ref=${ref_dir}/${this_test}

temp1=$TMPDIR/temp1.$this_test.grib1
temp2=$TMPDIR/temp2.$this_test.grib1
output=$TMPDIR/temp.$this_test.output

convert()
{
   input=$1
   output=$2

   $tools_dir/grib_set -s deleteLocalDefinition=1 $input $temp1
   $tools_dir/grib_set -s setLocalDefinition=1    $temp1 $temp2
   $tools_dir/grib_set -s mars.class=j5,mars.stream=moda $temp2 $output
   rm -f $temp2
}

input=$my_data/fcst_phy2m.201205_00
convert $input $output

# There should be no 'time' and 'step' keys
keys=`$tools_dir/grib_ls -m $output | sed -n 2p | sed -e 's/  */:/g'`
[ "$keys" = "domain:levtype:param:date:class:type:stream:expver:" ]

res=`$tools_dir/grib_get -m $output`
[ "$res" = "g sfc 134 20120501 j5 an moda 0001" ]

# Clean up
rm -f $temp1 $temp2 $output
