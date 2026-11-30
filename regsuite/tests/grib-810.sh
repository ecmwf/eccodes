#!/bin/sh

# DESCRIPTION: GRIB-810: Update descriptions and units of wave parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=810
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib

check_unit()
{
   paramID=$1
   edition=$2
   expected=$3

   sample=$samples_dir/GRIB$edition.tmpl
   
   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample $temp
   paramId=`$tools_dir/grib_get -p units $temp`
   [ "$paramId" = "$expected" ]
}

check_unit 140211 1 Numeric
check_unit 140212 1 Numeric
check_unit 140214 1 Numeric

for e in 1 2; do
    check_unit 140222 $e radians
    check_unit 140225 $e radians
    check_unit 140228 $e radians
    check_unit 140233 $e dimensionless
    check_unit 140252 $e dimensionless
    check_unit 140253 $e dimensionless
    check_unit 140254 $e dimensionless
done

# Clean up
rm -f $temp
