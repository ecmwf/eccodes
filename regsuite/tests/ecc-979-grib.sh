#!/bin/sh

# DESCRIPTION: ECC-979: encode double values on scaledValueOf/scaleFactorOf keys

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-979
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

# Should be able to ENCODE earthMajorAxis (uses from_scale_factor_scaled_value)
# Also the conversion to metres should preserve the decimals
${tools_dir}/grib_set -s \
  shapeOfTheEarth=3,earthMajorAxis=6378.137,earthMinorAxis=6356.75231425 \
$sample2 $temp

r=`${tools_dir}/grib_get -F%.5f -p earthMajorAxis,earthMajorAxisInMetres,earthMinorAxis,earthMinorAxisInMetres $temp`
[ "$r" = '6378.13700 6378137.00000 6356.75231 6356752.31000' ]



rm -f $temp
