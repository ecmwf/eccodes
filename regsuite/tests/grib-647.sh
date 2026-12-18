#!/bin/sh

# DESCRIPTION: GRIB-647: UERRA related setup

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=647
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.${my_ID}.grib2

# Oper
$tools_dir/grib_set -s tablesVersion=14,productionStatusOfProcessedData=8 $sample2 $temp
$tools_dir/grib_dump -O $temp |\
  grep -q 'productionStatusOfProcessedData.*Uncertainties in ensembles of regional re-analysis project'

grib_check_key_equals $temp mars.class,mars.expver "ur prod"


# Test
$tools_dir/grib_set -s tablesVersion=14,productionStatusOfProcessedData=9 $sample2 $temp
$tools_dir/grib_dump -O $temp |\
  grep -q 'productionStatusOfProcessedData.*Uncertainties in ensembles of regional re-analysis project test'

grib_check_key_equals $temp mars.class,mars.expver "ur test"


###############################
rm -f $temp
