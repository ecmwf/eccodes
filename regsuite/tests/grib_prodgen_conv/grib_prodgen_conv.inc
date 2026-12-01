#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: Do the conversions from grib1 to grib2 with JPEG for ProdGen

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=ProdGenConv
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.prodgen_conv.grib2
filter=$my_data/my.COMBINED2.filter

# Note: Reference file Archive/EHD08060000080800000001.ECL50DG1GTS001
#       was the only one which produced a difference, message 7 packing

cd $my_data
for f in $(regsuite_part *.grib1e); do
   # Remove extension
   base=`echo $f | sed -e "s/\.grib1e//"`
   grib1=$f
   ref=$my_ref/$base
   my_conv=$temp
   rm -f $my_conv

   # Convert and compare with reference
   # echo "$f"
   $tools_dir/grib_filter -g -o $my_conv $filter $grib1
   $tools_dir/grib_compare -b tablesVersion,totalLength,section7Length,shapeOfTheEarth $ref $my_conv
done

rm -f $temp
