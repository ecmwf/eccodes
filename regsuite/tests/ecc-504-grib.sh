#!/bin/sh

# DESCRIPTION: ECC-504: New parameters needed for system 5 seasonal forecast

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-504
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample1=$samples_dir/GRIB1.tmpl
temp=$TMPDIR/temp.$this_test.grib

KEYS="shortName,units,name"

g1_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   info=`$tools_dir/grib_get -p $KEYS $temp`
   [ "$info" = "$expected" ]
   
   t2v=`echo $paramID | cut -c 1-3`
   iop=`echo $paramID | cut -c 4-6`
   $tools_dir/grib_set -s table2Version=$t2v,indicatorOfParameter=$iop $sample1 $temp
   grib_check_key_equals $temp paramId $paramID
}

#########################
# GRIB1 params
#########################
# g1_local paramId "shortName units name"
g1_local   172008  "msror m s**-1 Time-mean surface runoff rate"
g1_local   172009  "mssror m s**-1 Time-mean sub-surface runoff rate"
g1_local   173008  "msrora m of water equivalent s**-1 Mean surface runoff rate anomaly"
g1_local   173009  "mssrora m of water equivalent s**-1 Mean sub-surface runoff rate anomaly"

# Clean up
rm -f $temp
