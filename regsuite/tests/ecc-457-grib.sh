#!/bin/sh

# DESCRIPTION: ECC-457: GRIB1 to GRIB2 conversion: total precipitation

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-457
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempDir=$TMPDIR/tempdir.test.${my_ID}
temp=temp.test.${my_ID}
sample1=$samples_dir/GRIB1.tmpl
sample2=$samples_dir/GRIB2.tmpl

rm -rf "$tempDir"
mkdir -p $tempDir
cd $tempDir

# Local Definition 5
# ----------------------
${tools_dir}/grib_set -s setLocalDefinition=1,localDefinitionNumber=5 $sample1 $temp.1
${tools_dir}/grib_set -s \
   forecastProbabilityNumber=2,totalNumberOfForecastProbabilities=25,thresholdIndicator=3,lowerThreshold=54,upperThreshold=56 \
   $temp.1 $temp.2
${tools_dir}/grib_set -s edition=2 $temp.2 $temp.3
# Now check all LD5 keys from grib1 made it into grib2
grib_check_key_equals $temp.3 forecastProbabilityNumber,totalNumberOfForecastProbabilities "2 25"
grib_check_key_equals $temp.3 probabilityType,scaledValueOfLowerLimit,scaledValueOfUpperLimit "2 54 56"


# Total Precip step==0
# ---------------------
# totalPrecip=data.tp.grib1
# mars << EOF >/dev/null
#  retrieve,
#   levtype=sfc, 
#   param = 228.128,
#   type=fc,
#   targ=$totalPrecip
# EOF
# [ -f "$totalPrecip" ]

# stepType should NOT change!
totalPrecip=$my_data/data1.tp.grib1
grib_check_key_equals $totalPrecip edition,marsType,step,stepType "1 fc 0 instant"
${tools_dir}/grib_set -s edition=2 $totalPrecip $temp

# Total Precip step==12
# ---------------------
# mars << EOF >/dev/null
#  retrieve,
#   levtype=sfc, 
#   param = 228.128,
#   type=fc,
#   step=12,
#   targ=$totalPrecip
# EOF
# [ -f "$totalPrecip" ]

# stepType should NOT change!
totalPrecip=$my_data/data2.tp.grib1
grib_check_key_equals $totalPrecip edition,marsType,step,stepType "1 fc 12 instant"
${tools_dir}/grib_set -s edition=2 $totalPrecip $temp


# Clean up
# --------------------
cd
rm -rf "$tempDir"
