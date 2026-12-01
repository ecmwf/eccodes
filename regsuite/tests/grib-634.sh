#!/bin/sh

# DESCRIPTION: GRIB-634: Update GRIB2 definitions WMO V14.0.0 templates/tables

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=634
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.${my_ID}.grib2

$tools_dir/grib_set -s tablesVersion=14 $sample2 $temp
$tools_dir/grib_dump -O $temp | grep -q 'Version implemented on 5 November 2014 *(grib2/tables/1.0.table)'

###############################
rm -f $temp
