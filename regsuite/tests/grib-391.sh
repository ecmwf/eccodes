#!/bin/sh

# DESCRIPTION: GRIB-391 Update of GRIB2 concepts for paramIds 167 & 168

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
this_test=GRIB-391
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

ukmofile1=${my_data}/tigge_egrr_sfc_2d.grib
ukmofile2=${my_data}/tigge_egrr_sfc_2t.grib
sample2=$samples_dir/GRIB2.tmpl
sampleTemp=$TMPDIR/GRIB2.$this_test.cosmo.tmpl
temp=$TMPDIR/temp.$this_test.grib


# UKMO 1.5m temp files must be recognized as TWO METRE TEMP!!

result=`$tools_dir/grib_get -n parameter $ukmofile1`
[ "$result" = "egrr 168 2d K 2 metre dewpoint temperature" ]

result=`$tools_dir/grib_get -n parameter $ukmofile2`
[ "$result" = "egrr 167 2t K 2 metre temperature" ]

# The new paramId 167 now has the scale value and factors
$tools_dir/grib_set -s centre=250 $sample2 $sampleTemp

$tools_dir/grib_set -s paramId=167 $sampleTemp $temp
result=`$tools_dir/grib_get -p scaledValueOfFirstFixedSurface,scaleFactorOfFirstFixedSurface $temp`
[ "$result" = "2 0" ]

$tools_dir/grib_set -s paramId=168 $sampleTemp $temp
result=`$tools_dir/grib_get -p scaledValueOfFirstFixedSurface,scaleFactorOfFirstFixedSurface $temp`
[ "$result" = "2 0" ]

#
# Params 121 and 122
#
cd ${my_data}
$tools_dir/grib_get -n parameter ecmf_122_121.small.grib egrr_122_121.small.grib lfpw_121.small.grib \
                       lfpw_122.small.grib > $temp
diff $temp ${my_ref}/params_121_122.ref


rm -f $sampleTemp $temp
