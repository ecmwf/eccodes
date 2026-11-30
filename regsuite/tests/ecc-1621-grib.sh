#!/bin/sh

# DESCRIPTION: ECC-1621: Valgrind error: grib_compare -H
# REQUIRES: valgrind

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-1621
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

VALG="valgrind --error-exitcode=1 -q"
for infile in $sample1 $sample2; do
    $VALG ${tools_dir}/grib_set -d4    $infile $temp
    $VALG ${tools_dir}/grib_compare -H $infile $temp
    $VALG ${tools_dir}/grib_compare -b dataFlag,referenceValue,binaryScaleFactor $infile $temp
done

rm -f $temp
