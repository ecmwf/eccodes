#!/bin/sh

# DESCRIPTION: ECC-432: GRIB2 local coding for SPP random field parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-432
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib

g1_local()
{
   paramID=$1

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
}

g2_local()
{
   paramID=$1

   # Test with ECMWF grib2 sample
   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   disc=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
   [ "$disc" = "191 0" ] # See ECC-2047
}
g2_wmo()
{
   paramID=$1

   # Test with a generic grib2 sample
   $tools_dir/grib_set -s centre=0,paramId=$paramID $sample2 $temp
   disc=`$tools_dir/grib_get -p discipline,parameterCategory $temp`
   [ "$disc" = "191 0" ] # See ECC-2047
}

for i in `seq 213101 213150`; do
  g1_local $i
  g2_local $i
  g2_wmo   $i
done


# Clean up
rm -f $temp
