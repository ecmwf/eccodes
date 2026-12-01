#!/bin/sh

# DESCRIPTION: ECC-963: Update parameters shortnames/names

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-963
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

KEYS="shortName,name"

g1_local()
{
   paramID=$1
   expected=$2

   # Test with ECMWF grib1 sample
   $tools_dir/grib_set -s paramId=$paramID $sample1 $temp
   info=`$tools_dir/grib_get -M -p $KEYS $temp`
   [ "$info" = "$expected" ]
}

#######################
# GRIB1 representation
#######################
g1_local 172146  "msshfl Time-mean surface sensible heat flux"
g1_local 172147  "mslhfl Time-mean surface latent heat flux"
g1_local 172169  "msdsrf Time-mean surface downward short-wave (solar) radiation flux"
g1_local 172175  "msdtrf Time-mean surface downward long-wave (thermal) radiation flux"
g1_local 172176  "msnsrf Time-mean surface net short-wave (solar) radiation flux"

# See https://jira.ecmwf.int/browse/ECC-1882
# g1_local 172149  "msnrf Time-mean surface net radiation flux (SW and LW)"

g1_local 172153  "mswhr Time-mean short-wave (solar) heating rate"
g1_local 172154  "mlwhr Time-mean long-wave (thermal) heating rate"
g1_local 172205  "mrort Time-mean runoff rate"
g1_local 173143  "mcpra Mean convective precipitation rate anomaly"

# Clean up
rm -f $temp
