#!/bin/sh

# DESCRIPTION: GRIB-1027: TypeOfFirstFixedSurface 118 should be mapped to the levtype=ml for UERRA

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-1027
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample2=$samples_dir/GRIB2.tmpl

for p in 8 9;do
  ${tools_dir}/grib_set -s productionStatusOfProcessedData=$p,tablesVersion=17,typeOfFirstFixedSurface=118 $sample2 $temp
  grib_check_key_equals $temp mars.levtype "ml"
done

rm -f $temp
