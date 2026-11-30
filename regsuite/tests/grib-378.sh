#!/bin/sh


# DESCRIPTION: GRIB-378 The MARS STEP key is incorrectly defined for stream=EDMM and type=AN

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-378
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$this_test.grib2
edmm_file=${my_data}/era1.edmm.an.grib2

# Check steps are correct
res=`$tools_dir/grib_get -p startStep,mars.step $edmm_file`
[ "$res" = "0 0" ]

# Change stream to edmo. For edmo class has to be REANALYSE
$tools_dir/grib_set -s stream=edmo,class=er $edmm_file $temp
res=`$tools_dir/grib_get -p mars.step $temp`
[ "$res" = "0" ]

# Clean up
rm -f $temp
