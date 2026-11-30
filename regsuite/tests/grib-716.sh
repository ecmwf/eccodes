#!/bin/sh

# DESCRIPTION: GRIB-716: request for additional MACC IFS aerosol parameters

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=716
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$my_ID.grib

KEYS="shortName,units,name"

testp()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
   
   rm -f $temp

   # Test with ECMWF grib2 sample
   $tools_dir/grib_set -s paramId=$paramID $sample2 $temp
   paramId=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$paramId" = "$expected" ]
}

testp 215093  "aot532 dimensionless Total aerosol optical thickness at 532 nm"
testp 215094  "naot532 dimensionless Natural (sea-salt and dust) aerosol optical thickness at 532 nm"
testp 215095  "aaot532 dimensionless Anthropogenic (black carbon, organic matter, sulphate) aerosol optical thickness at 532 nm"


testp 215180  "aerext355 m**-1 Aerosol extinction coefficient at 355 nm"
testp 215181  "aerext532 m**-1 Aerosol extinction coefficient at 532 nm"
testp 215182  "aerext1064 m**-1 Aerosol extinction coefficient at 1064 nm"
testp 215183  "aerbackscattoa355 m**-1 sr**-1 Aerosol backscatter coefficient at 355 nm (from top of atmosphere)"
testp 215184  "aerbackscattoa532 m**-1 sr**-1 Aerosol backscatter coefficient at 532 nm (from top of atmosphere)"
testp 215185  "aerbackscattoa1064 m**-1 sr**-1 Aerosol backscatter coefficient at 1064 nm (from top of atmosphere)"
testp 215186  "aerbackscatgnd355 m**-1 sr**-1 Aerosol backscatter coefficient at 355 nm (from ground)"
testp 215187  "aerbackscatgnd532 m**-1 sr**-1 Aerosol backscatter coefficient at 532 nm (from ground)"
testp 215188  "aerbackscatgnd1064 m**-1 sr**-1 Aerosol backscatter coefficient at 1064 nm (from ground)"

# Clean up
rm -f $temp
