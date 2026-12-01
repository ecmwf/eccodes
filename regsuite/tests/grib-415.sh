#!/bin/sh

# DESCRIPTION: GRIB-415: Cannot set level to float
# Also see GRIB-725

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=415
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.$my_ID.grib2

# Unpack levels as INTEGER (default) and DOUBLE
input=${my_data}/data.msg09.grib2
r=`${tools_dir}/grib_get -p bottomLevel,topLevel,bottomLevel:d,topLevel:d $input`
[ "$r" = "7 2 7.29 2.43" ]

# GRIB-725
r=`${tools_dir}/grib_get -p level:d $input`
[ "$r" = "2.43" ]

# Create grib with only ONE LEVEL, for which level, topLevel and bottomLevel are all equal
# Note: Due to bug GRIB-74 in setting typeOfSecondFixedSurface
# we have to RESTORE the other keys
# (scaleFactorOfFirstFixedSurface and scaledValueOfFirstFixedSurface)
#
KEYS="typeOfSecondFixedSurface=255,scaleFactorOfFirstFixedSurface=2,scaledValueOfFirstFixedSurface=243"
${tools_dir}/grib_set -s $KEYS $input $temp
r=`${tools_dir}/grib_get -p level,level:d $temp`
[ "$r" = "2 2.43" ]

# GRIB-725
# since there is only one level, the user should be decoding "level" as a double and NOT
# topLevel and bottomLevel!! This is a hack! Ideally topLevel and bottomLevel would also
# be decodable as double but this does not work
r=`${tools_dir}/grib_get -p topLevel:d,bottomLevel:d $temp`
[ "$r" = "2 2" ]

rm -f $temp
