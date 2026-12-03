#!/bin/sh

# Always source the include script
. ./include

# DESCRIPTION: step Units, end of overall time interval etc


# Point to where the data is to be found and the reference files
my_data=${data_dir}/StepUnits
my_ref=${ref_dir}/StepUnits
this_test=step-units

temp=$TMPDIR/temp.$this_test.grib_ls.out
tmpGrib2=$TMPDIR/temp.$this_test.grib2
rm -f $temp

#set -x
cd ${my_data}
# sample=regular_ll_sfc_grib2.tmpl

# GRIB-184
# Decoding instantaneous fields
${tools_dir}/grib_ls -ntime codedTimeRangeMinute.grib2 > $temp
#diff $temp ${my_ref}/codedTimeRangeMinute1.grib_ls > /dev/null

set `${tools_dir}/grib_get -pstepUnits:s codedTimeRangeMinute.grib2`
#[ "$1" = "m" ]

# Encoding instantaneous fields
${tools_dir}/grib_set -s stepUnits=m,step=10 ${samples_dir}/regular_ll_sfc_grib2.tmpl $tmpGrib2
set `${tools_dir}/grib_get -p indicatorOfUnitOfTimeRange,forecastTime $tmpGrib2`
[ "$1" = "0" ]
[ "$2" = "10" ]

# ------------------------------------------------------------------------------------
# Encoding non-instantaneous field
#${tools_dir}/grib_set -s stepUnits=m,shortName=2t,dataType=fc,stepType='max',startStep=10,endStep=20 $sample $tmpGrib2
#${tools_dir}/grib_ls -ntime $tmpGrib2 > $temp
#diff $temp ${my_ref}/ref1.grib2.grib_ls > /dev/null

#${tools_dir}/grib_ls -s stepUnits=m -ntime $tmpGrib2 > $temp
#diff $temp ${my_ref}/ref2.grib2.grib_ls > /dev/null

# GRIB-180
# Date of stepRange.grib1 is 2006-03-16 and hr=12 and P1=0, P2=19. So 19hrs after that datetime should give
# 2006-03-17 and hr=7 which is end of overall time interval
${tools_dir}/grib_set -s edition=2 stepRange.grib1 $tmpGrib2
result=`${tools_dir}/grib_get -p year,month,day,hour,minute,second $tmpGrib2`
[ "$result" = "2006 3 16 12 0 0" ]

KEYS="yearOfEndOfOverallTimeInterval,\
monthOfEndOfOverallTimeInterval,\
dayOfEndOfOverallTimeInterval,\
hourOfEndOfOverallTimeInterval,\
minuteOfEndOfOverallTimeInterval,\
secondOfEndOfOverallTimeInterval"
result=`${tools_dir}/grib_get -p $KEYS $tmpGrib2`
[ "$result" = "2006 3 17 7 0 0" ]

rm -f $temp
rm -f $tmpGrib2
