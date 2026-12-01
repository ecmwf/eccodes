#!/bin/sh

# DESCRIPTION: ECC-968: Support BUFR edition 0

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=ECC-968
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempText=temp.test.${my_ID}.txt
tempBufr=temp.test.${my_ID}.bufr
tempRef=temp.test.${my_ID}.ref


cd $TMPDIR
# See https://jira.ecmwf.int/browse/SUP-3614
# mars << EOF  1>/dev/null
#  RET,
#    DATE=19920301,
#    TIME=0000,
#    RANGE=1439,
#    TYPE=OB,
#    REPRES=BU,
#    FORMAT=PACKED,
#    OBSTYPE=13, 
#    target=edition0.bufr
# EOF


input=${my_data}/edition0.bufr
${tools_dir}/bufr_dump -p $input > $tempText
count=`${tools_dir}/bufr_count  $input`
[ $count -eq 1549 ]

# Check bufr_get issues no errors
${tools_dir}/bufr_get -n ls -w count=1 $input

# Get 1st message and check its dump
${tools_dir}/bufr_copy -w count=1 $input $tempBufr
${tools_dir}/bufr_dump -p $tempBufr > $tempText

cat > $tempRef <<EOF
dataPresentIndicator= {
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 
      0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 
      1, 1, 1, 1, 1, 0, 1, 1, 0, 0, 
      0, 0}
edition=0
bufrHeaderCentre=98
dataCategory=1
dataSubCategory=13
localTablesVersionNumber=0
yearOfCentury=92
month=3
day=1
hour=0
minute=0
masterTablesVersionNumber=0
rdbType=1
oldSubtype=13
localYear=1992
localMonth=3
localDay=1
localHour=0
localMinute=0
localSecond=0
rdbtimeDay=1
rdbtimeHour=0
rdbtimeMinute=10
rdbtimeSecond=33
rectimeDay=1
rectimeHour=0
rectimeMinute=8
rectimeSecond=10
restricted=0
correction1=0
correction1Part=1
correction2=0
correction2Part=0
correction3=0
correction3Part=0
correction4=0
correction4Part=0
qualityControl=70
newSubtype=0
numberOfSubsets=1
localLatitude=52.7
localLongitude=2.3
ident="62102"
observedData=1
compressedData=0
unexpandedDescriptors={
      308004, 262032, 101032, 031192, 063191, 101023, 063192 }
shipOrMobileLandStationIdentifier="62102"
directionOfMotionOfMovingObservingPlatform=0
movingObservingPlatformSpeed=0
stationType=0
year=1992
#2#month=3
#2#day=1
#2#hour=0
#2#minute=0
latitude=52.7
longitude=2.3
nonCoordinatePressure=MISSING
pressureReducedToMeanSeaLevel=101990
3HourPressureChange=-120
characteristicOfPressureTendency=7
windDirectionAt10M=180
windSpeedAt10M=8
airTemperatureAt2M=280.7
dewpointTemperatureAt2M=277.8
relativeHumidity=MISSING
horizontalVisibility=40950
presentWeather=MISSING
pastWeather1=MISSING
pastWeather2=MISSING
cloudCoverTotal=MISSING
verticalSignificanceSurfaceObservations=1
cloudAmount=MISSING
heightOfBaseOfCloud=MISSING
#1#cloudType=62
#2#cloudType=61
#3#cloudType=60
oceanographicWaterTemperature=278.2
#1#dataPresentIndicator=0
#2#dataPresentIndicator=0
#3#dataPresentIndicator=0
#4#dataPresentIndicator=0
#5#dataPresentIndicator=0
#6#dataPresentIndicator=0
#7#dataPresentIndicator=0
#8#dataPresentIndicator=0
#9#dataPresentIndicator=0
#10#dataPresentIndicator=0
#11#dataPresentIndicator=0
#12#dataPresentIndicator=1
#13#dataPresentIndicator=0
#14#dataPresentIndicator=0
#15#dataPresentIndicator=0
#16#dataPresentIndicator=0
#17#dataPresentIndicator=0
#18#dataPresentIndicator=0
#19#dataPresentIndicator=0
#20#dataPresentIndicator=1
#21#dataPresentIndicator=1
#22#dataPresentIndicator=1
#23#dataPresentIndicator=1
#24#dataPresentIndicator=1
#25#dataPresentIndicator=1
#26#dataPresentIndicator=0
#27#dataPresentIndicator=1
#28#dataPresentIndicator=1
#29#dataPresentIndicator=0
#30#dataPresentIndicator=0
#31#dataPresentIndicator=0
#32#dataPresentIndicator=0
qcApplication=MISSING
#1#percentConfidence=70
#2#percentConfidence=70
#3#percentConfidence=70
#4#percentConfidence=70
#5#percentConfidence=70
#6#percentConfidence=70
#7#percentConfidence=70
#8#percentConfidence=70
#9#percentConfidence=70
#10#percentConfidence=90
#11#percentConfidence=90
#12#percentConfidence=70
#13#percentConfidence=77
#14#percentConfidence=79
#15#percentConfidence=70
#16#percentConfidence=70
#17#percentConfidence=74
#18#percentConfidence=74
#19#percentConfidence=70
#20#percentConfidence=75
#21#percentConfidence=79
#22#percentConfidence=79
#23#percentConfidence=70

EOF


diff $tempRef $tempText


# Clean up
rm -f $tempText $tempBufr
