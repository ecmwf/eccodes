#!/bin/sh

# DESCRIPTION: GRIB-358 local definition 14 only allows up to channel number 255

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-358
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp=$TMPDIR/temp.$this_test.grib2
chan=1000999

$tools_dir/grib_set -s \
setLocalDefinition=1,localDefinitionNumber=14,deleteExtraLocalSection=1,\
productDefinitionTemplateNumber=40033,NB=1,channelNumber=$chan,number=13 \
$sample2 $temp

result=`$tools_dir/grib_get -p NB,perturbationNumber,channelNumber $temp`
[ "$result" = "1 13 $chan" ]

# Now do a MARS request and get a grib1 file for brightness temp
#echo "Doing MARS request..."
#mars_target=$TMPDIR/satellite.$this_test.grib1
#cd $TMPDIR
#mars ${my_data}/mars.request> /dev/null
#[ -f "$mars_target" ]
#echo "MARS request completed"

mars_target=$my_data/satellite.$this_test.grib1

# This must have had LD14 grib1
result=`$tools_dir/grib_get -pedition,localDefinitionNumber,channelNumber $mars_target`
[ "$result" = "1 14 6" ]

# Convert to grib2. Should keep LD and channelNumber
$tools_dir/grib_set -s edition=2,perturbationNumber=13,productDefinitionTemplateNumber=40033,NB=1 $mars_target $temp
result=`$tools_dir/grib_get -p NB,number,channelNumber $temp`
[ "$result" = "1 13 6" ]

# WMO have now added template 4.33 and 4.34
$tools_dir/grib_set -s productDefinitionTemplateNumber=33 $sample2 $temp
$tools_dir/grib_get -p numberOfContributingSpectralBands,perturbationNumber $temp >/dev/null

$tools_dir/grib_set -s productDefinitionTemplateNumber=34 $sample2 $temp
$tools_dir/grib_get -p numberOfContributingSpectralBands,perturbationNumber,numberOfTimeRange $temp >/dev/null

# Clean up
# rm -f $mars_target
rm -f $temp
