#!/bin/sh

# DESCRIPTION: GRIB-725: Reading level-number with grib-independent 'level' key

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=725
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB2.tmpl
tempGrib=$TMPDIR/temp.$my_ID.grib
tempText=$TMPDIR/temp.$my_ID.txt

# This is a grib2 with TWO surfaces. The "level" key is assigned to topLevel
input=${my_data}/gfs.msg222.grib2
res=`${tools_dir}/grib_get -p level:d,topLevel:d,bottomLevel:d $input`
[ "$res" = "0.1 0.1 0.4" ]

# Create grib with one surface
KEYS="typeOfFirstFixedSurface=100,scaledValueOfFirstFixedSurface=6,scaleFactorOfFirstFixedSurface=-1"
${tools_dir}/grib_set -s $KEYS $sample $tempGrib
grib_check_key_equals $tempGrib typeOfSecondFixedSurface 255

# Get MARS keys (sorted so order-independent)
${tools_dir}/grib_ls -jm $tempGrib | grep '^  *"' | sort > $tempText
diff $my_ref/marskeys.ref $tempText

#res=`${tools_dir}/grib_get -m $tempGrib`
#[ "$res" = "20070323 1200 0 pl 0.6 130" ]

res=`${tools_dir}/grib_get -p pressureUnits,typeOfLevel,level,topLevel,bottomLevel,mars.levelist $tempGrib`
[ "$res" = "Pa isobaricInPa 60 60 60 0.6" ]

rm -f $tempGrib $tempText
