#!/bin/sh

# DESCRIPTION: GRIB-326 Setting stream to "elda" should change the productDefinitionTemplateNumber

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-326
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/delme.$this_test.grib2

streams="enda elda ewla"

for a_strm in $streams; do
	$tools_dir/grib_set -s stream=$a_strm $my_data/errgrib_xyz.msg1.grib2 $temp
	result=`$tools_dir/grib_get -p productDefinitionTemplateNumber,perturbationNumber $temp`
	[ "$result" = "1 0" ]
done

rm -f $temp

