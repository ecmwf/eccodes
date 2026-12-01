#!/bin/sh

# DESCRIPTION: GRIB-492 Setting indicatorOfTypeOfLevel can fail

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=492
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB1.tmpl
temp1=$TMPDIR/temp1.$my_ID.grib1
temp2=$TMPDIR/temp2.$my_ID.grib1

# Just set indicatorOfTypeOfLevel. Then topLevel bottomLevel
# should not be set  to 500!!
$tools_dir/grib_set -s indicatorOfTypeOfLevel=110 $sample $temp1
res=`$tools_dir/grib_get -p indicatorOfTypeOfLevel:l,topLevel,bottomLevel $temp1`
[ "$res" = "110 0 0" ]

# Now set all 3 keys
$tools_dir/grib_set -s indicatorOfTypeOfLevel=110,topLevel=4,bottomLevel=5 $sample $temp1
res=`$tools_dir/grib_get -p indicatorOfTypeOfLevel:l,topLevel,bottomLevel $temp1`
[ "$res" = "110 4 5" ]

# Try another indicatorOfTypeOfLevel which has just one key 'level'
$tools_dir/grib_set -s indicatorOfTypeOfLevel=210 $sample $temp1
res=`$tools_dir/grib_get -p indicatorOfTypeOfLevel:l,level $temp1`
[ "$res" = "210 500" ]

# Clean up
rm -f $temp1
