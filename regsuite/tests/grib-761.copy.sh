#!/bin/sh

# DESCRIPTION: GRIB-761: S2S parameters recognition must ignore local concepts

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=761
this_test=GRIB-$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

sample2=$samples_dir/GRIB2.tmpl
temp1=$TMPDIR/temp1.$this_test.grib2
temp2=$TMPDIR/temp2.$this_test.grib2

# Decoding
#######################
cnmc_in=$my_data/s2s_mn2t6.test.grib2
grib_check_key_equals $cnmc_in "centre,paramId,shortName,units,name" "cnmc 122 mn2t6 K Minimum temperature at 2 metres in the last 6 hours"
cnmc_in=$my_data/s2s_mx2t6.test.grib2
grib_check_key_equals $cnmc_in "centre,paramId,shortName,units,name" "cnmc 121 mx2t6 K Maximum temperature at 2 metres in the last 6 hours"


ecmf_in=$my_data/2t.ecmwf.grb2
grib_check_key_equals $ecmf_in "centre,paramId,shortName,units,name" "ecmf 167 2t K 2 metre temperature"
grib_check_key_equals $ecmf_in "mars.origin" "ecmf"

cnmc_in=$my_data/2t.cnr.test.grb2
grib_check_key_equals $cnmc_in "centre,paramId,shortName,units,name" "cnmc 167 2t K 2 metre temperature"
grib_check_key_equals $cnmc_in "mars.expver,mars.origin" "test isac"

cnmc_in=$my_data/2t.cnr.prod.grb2
grib_check_key_equals $cnmc_in "centre,paramId,shortName,units,name" "cnmc 167 2t K 2 metre temperature"
grib_check_key_equals $cnmc_in "mars.expver,mars.origin" "prod isac"

# sea-ice and dewpoint temp
cnmc_in=$my_data/ci.cnr.grib2
grib_check_key_equals $cnmc_in "centre,paramId,shortName,units,name" "cnmc 31 ci (0 - 1) Sea ice area fraction"

cnmc_in=$my_data/2d.cnr.grib2
grib_check_key_equals $cnmc_in "centre,paramId,shortName,units,name" "cnmc 168 2d K 2 metre dewpoint temperature"


# Note: mars keys for the cnmc file are shifted! origin is not at beginning anymore
cnmc_in=$my_data/2t.cnr.test.grb2
mars1=`${tools_dir}/grib_get -m $cnmc_in`
[ "$mars1" = "19810401 sfc 0 20150326 0000 720-744 167 test s2 glob isac cf enfh" ]

cnmc_in=$my_data/2t.cnr.prod.grb2
mars1=`${tools_dir}/grib_get -m $cnmc_in`
[ "$mars1" = "19810401 sfc 0 20150326 0000 720-744 167 prod s2 glob isac cf enfh" ]

# ECMWF mars keys should not be affected (same order etc)
mars2=`${tools_dir}/grib_get -m $ecmf_in`
[ "$mars2" = "ecmf 20100925 sfc 0 20140925 0000 744-768 167 test s2 glob cf enfh" ]

# Encoding
#######################
# ${tools_dir}/grib_set -s centre=cnmc,productDefinitionTemplateNumber=8,paramId=500012 $sample2 $temp1

${tools_dir}/grib_set -s centre=cnmc,paramId=167 $sample2 $temp1
grib_check_key_equals $temp1 "centre,subCentre,paramId,shortName,units,name" "cnmc 0 167 2t K 2 metre temperature"

${tools_dir}/grib_set -s centre=cnmc,shortName=2t $sample2 $temp1
grib_check_key_equals $temp1 "centre,subCentre,paramId,shortName,units,name" "cnmc 0 167 2t K 2 metre temperature"

# sea-ice and dewpoint temp
${tools_dir}/grib_set -s centre=cnmc,paramId=168 $sample2 $temp1
grib_check_key_equals $temp1 "centre,subCentre,paramId,shortName,units,name" "cnmc 0 168 2d K 2 metre dewpoint temperature"
${tools_dir}/grib_set -s centre=cnmc,paramId=31  $sample2 $temp1
#grib_check_key_equals $temp1 "centre,subCentre,paramId,shortName,units,name" "cnmc 0 31 ci (0 - 1) Sea-ice cover"

# Clean up
rm -f $temp1 $temp2
