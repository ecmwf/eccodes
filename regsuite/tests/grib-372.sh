#!/bin/sh

# DESCRIPTION: GRIB-372 Some surface data in GRIB Edition 2 appear to have mars.levelist, when it shouldn't

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-372
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$this_test.grib2

# type 101 is sfc
$tools_dir/grib_set -s typeOfFirstFixedSurface=101 $sample $temp
result=`$tools_dir/grib_get -m $temp`
[ "$result" = "20070323 1200 0 sfc 130" ]

# levelist should be gone
res=`$tools_dir/grib_get -f -p mars.levtype,mars.levelist $temp`
[ "$res" = "sfc not_found" ]


# Clean up
rm -f $temp
