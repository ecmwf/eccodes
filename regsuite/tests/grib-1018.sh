#!/bin/sh

# DESCRIPTION: GRIB-1018: surface air relative humidity from UKMO must be matched to UERRA paramId=260242

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=GRIB-1018
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/test.temp.${my_ID}


# UERRA paramId 201 and 202 from UKMO
# Minimum and Maximum temperature at 2 metres since previous post-processing
# ------------------------------------------------------------
input=$my_data/ukmo.max.grib2
grib_check_key_equals $input "centre,typeOfStatisticalProcessing,paramId,shortName" "egrr 2 201 mx2t"

input=$my_data/ukmo.min.grib2
grib_check_key_equals $input "centre,typeOfStatisticalProcessing,paramId,shortName" "egrr 3 202 mn2t"


# Surface air relative humidity
# Original grib2 file from UKMO: det.an.sl.2008080512.grib2
# ------------------------------------------------------------
input=$my_data/msg10.relhum.nodata.grib2
grib_check_key_equals $input "centre,paramId,shortName,units" "egrr 260242 2r %"



rm -f $temp
