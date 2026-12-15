#!/bin/sh
# (C) Copyright 2005- ECMWF.
#
# This software is licensed under the terms of the Apache Licence Version 2.0
# which can be obtained at http://www.apache.org/licenses/LICENSE-2.0.
#
# In applying this licence, ECMWF does not waive the privileges and immunities granted to it by
# virtue of its status as an intergovernmental organisation nor does it submit to any jurisdiction.
#

. ./include.ctest.sh

cd ${data_dir}/bufr

# Define a common label for all the tmp files
label="bufr_filter_extract_subsets"

# Create log file
fLog=${label}".log"
rm -f $fLog
touch $fLog

fBufrTmp1=temp1.${label}.bufr
fBufrTmp2=temp2.${label}.bufr
fBufrTmp3=temp3.${label}.bufr

# Define filter rules file
fRules=${label}.filter

#-----------------------------------------------------------
# Test:  extract without unpacking
#-----------------------------------------------------------
set +e
echo 'set extractSubset=1; set doExtractSubsets=1;' | ${tools_dir}/codes_bufr_filter - aaen_55.bufr > $fLog 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Could not extract subset" $fLog
rm -f $fLog

#-----------------------------------------------------------
# Test:  extract subsets which do not exist
#-----------------------------------------------------------
# The first file has 12 subsets (uncompressed data) and the second has 18 (compressed data)
for f in synop_multi_subset.bufr g2nd_208.bufr; do
  for s in 'extractSubset=19' \
           'extractSubsetIntervalStart=10; set extractSubsetIntervalEnd=19' \
           'extractSubsetList={1,19}' 'extractSubsetList={1,0}'; do
    # Request them after a successful extraction, which changes numberOfSubsets
    cat > $fRules <<EOF
 set unpack=1;
 set extractSubset=2;
 set doExtractSubsets=1;
 set $s;
 set doExtractSubsets=1;
EOF
    set +e
    ${tools_dir}/codes_bufr_filter $fRules $f > $fLog 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    grep -q "Invalid subset number" $fLog
  done
done
rm -f $fLog $fRules

#-----------------------------------------------------------
# Test:  extract subsets uncompressed data
#-----------------------------------------------------------
cat > $fRules <<EOF
 set unpack=1;

 set extractSubset=4;
 set doExtractSubsets=1;
 write;

 set extractSubset=2;
 set doExtractSubsets=1;
 write;

 set extractSubsetIntervalStart=5;
 set extractSubsetIntervalEnd=8;
 set doExtractSubsets=1;
 write;

 set extractSubsetList={1,3};
 set doExtractSubsets=1;
 write;
EOF

f="synop_multi_subset.bufr"
fOut="extract.bufr"

echo "Test: extract subsets uncompressed data" >> $fLog
echo "file: $f" >> $fLog
${tools_dir}/codes_bufr_filter -o ${fOut} $fRules $f 2>> $fLog 1>> $fLog

cat > ${fRules} <<EOF
set unpack=1;
print "stationNumber=[stationNumber!13]";
EOF

${tools_dir}/codes_bufr_filter $fRules $f $fOut > ${fOut}.log

cat > ${fOut}.log.ref <<EOF
stationNumber=27 84 270 272 308 371 381 382 387 413 464 485
stationNumber=272
stationNumber=84
stationNumber=308 371 381 382 84
stationNumber=308 371 381 382 84 27 270
EOF

diff ${fOut}.log.ref ${fOut}.log

rm -f ${fOut}.log ${fOut}.log.ref
rm -f $fLog $fRules ${fOut}


#-----------------------------------------------------------
# Test:  extract subsets compressed data
#-----------------------------------------------------------
cat > $fRules <<EOF
set unpack=1;

set extractSubset=10;
set doExtractSubsets=1;
write;

set extractSubsetIntervalStart=3;
set extractSubsetIntervalEnd=8;
set doExtractSubsets=1;
write;
EOF

f="g2nd_208.bufr"
fOut="$label.g2nd_208.bufr.out"

echo "Test: extract subsets compressed data" >> $fLog
echo "file: $f" >> $fLog
${tools_dir}/codes_bufr_filter -o $fOut $fRules $f 2>> $fLog 1>> $fLog

cat > ${fRules} <<EOF
set unpack=1;
print "=== message number [count]";
print "numberOfSubsets=[numberOfSubsets]";
print "solarElevation=[solarElevation!10]";
print "fieldOfViewNumber=[fieldOfViewNumber!10]";
print "orbitNumber=[orbitNumber!10]";
print "casRegistryNumber=[casRegistryNumber!10]";
EOF

${tools_dir}/codes_bufr_filter $fRules $fOut  > ${f}.log

cat > ${f}.log.ref <<EOF
=== message number 1
numberOfSubsets=1
solarElevation=33.2
fieldOfViewNumber=1
orbitNumber=2147483647
casRegistryNumber=10102-44-0
=== message number 2
numberOfSubsets=7
solarElevation=29.71 29.23 37.21 36.78 36.34 35.46 33.2
fieldOfViewNumber=2 2 0 0 0 1 1
orbitNumber=2147483647
casRegistryNumber=10102-44-0
EOF

diff ${f}.log.ref ${f}.log

rm -f ${f}.log ${f}.log.ref
rm -f $fLog $fOut $fRules

#-----------------------------------------------------------
# Test: Simple thinning
#-----------------------------------------------------------
cat > $fRules <<EOF
set simpleThinningSkip=36;
set doSimpleThinning=1;
write;
assert(numberOfSubsets == 5);
EOF

f="imssnow.bufr"

echo "Test: Simple thinning" >> $fLog
echo "file: $f" >> $fLog

${tools_dir}/codes_bufr_filter -o $fBufrTmp1 $fRules $f

cat > $fRules <<EOF
set unpack=1;
print "latitude=[latitude]";
print "longitude=[longitude]";
print "height=[height]";
EOF

${tools_dir}/codes_bufr_filter $fRules $fBufrTmp1 > ${f}.log

cat > ${f}.log.ref <<EOF
latitude=4.93301 5.17216 5.40243 5.62361 7.86075
longitude=118.16205 117.41896 116.66977 115.91467 99.56805
height=119 231 587 187 23
EOF

diff ${f}.log.ref ${f}.log

rm -f ${f}.log ${f}.log.ref $fBufrTmp1 $fLog $fRules
#-----------------------------------------------------------
# Test: subset extraction constant values
#-----------------------------------------------------------
cat > $fRules <<EOF
set numberOfSubsets=10;
set compressedData=1;
set unexpandedDescriptors={5002};
set latitude={0,0,0,0,0,0,0,1,0,0};
set pack=1;
write;
EOF

f="go15_87.bufr"

echo "Test: subset extraction constant values" >> $fLog
echo "file: $f" >> $fLog

${tools_dir}/codes_bufr_filter -o $fBufrTmp1 $fRules $f

cat > $fRules <<EOF
set unpack=1;
set extractSubsetIntervalStart=1;
set extractSubsetIntervalEnd=4;
set doExtractSubsets=1;
write;
EOF

${tools_dir}/codes_bufr_filter -o $fBufrTmp2 $fRules $fBufrTmp1

cat > $fRules <<EOF
set unpack=1;
print "latitude=[latitude]";
EOF

${tools_dir}/codes_bufr_filter $fRules $fBufrTmp2 > ${f}.log

cat > ${f}.log.ref <<EOF
latitude=0
EOF
diff ${f}.log.ref ${f}.log


# ECC-2055: Splitting subsets with bufr_filter produces incorrect header values
cat > $fRules <<EOF
 transient saved_satID = satelliteID;
 set unpack=1;
 set extractSubset=4;
 set doExtractSubsets=1;
 assert ( numberOfSubsets == localNumberOfObservations );
 assert ( satelliteID == saved_satID );
EOF
${tools_dir}/codes_bufr_filter $fRules mhen_55.bufr


# Extract to different output files
# ---------------------------------
cat > $fRules <<EOF
  set numberOfSubsets=3;
  set unexpandedDescriptors={1021};
  set synopticFeatureIdentifier={11,12,13};
  set pack=1;
  write;
EOF
${tools_dir}/codes_bufr_filter -o $fBufrTmp1 $fRules $ECCODES_SAMPLES_PATH/BUFR4_local_satellite.tmpl
cat > $fRules <<EOF
 set unpack=1;
 set extractSubset=2;
 set doExtractSubsets=1;
 write "$fBufrTmp2";

 set extractSubset=3;
 set doExtractSubsets=1;
 write "$fBufrTmp3";
EOF
${tools_dir}/codes_bufr_filter $fRules $fBufrTmp1

v2=$( ${tools_dir}/bufr_get -s unpack=1 -p synopticFeatureIdentifier $fBufrTmp2)
v3=$( ${tools_dir}/bufr_get -s unpack=1 -p synopticFeatureIdentifier $fBufrTmp3)
[ "$v2" = "12" ]
[ "$v3" = "13" ]
${tools_dir}/bufr_compare -b synopticFeatureIdentifier $fBufrTmp2 $fBufrTmp3


# Repeated extraction and thinning: compressed data with several string elements
# ------------------------------------------------------------------------------
cat > $fRules <<EOF
  set numberOfSubsets=4;
  set compressedData=1;
  set unexpandedDescriptors={1015,1019,1063,12001};
  set stationOrSiteName={"A1","A2","A3","A4"};
  set longStationName={"B1","B2","B3","B4"};
  set icaoLocationIndicator={"C1","C2","C3","C4"};
  set airTemperature={280,281,282,283};
  set pack=1;
  write;
EOF
${tools_dir}/codes_bufr_filter -o $fBufrTmp1 $fRules $ECCODES_SAMPLES_PATH/BUFR4.tmpl

cat > $fRules <<EOF
 set unpack=1;
 set extractSubsetList={1,2};
 set doExtractSubsets=1;
 write "$fBufrTmp2";

 set extractSubsetList={3,4};
 set doExtractSubsets=1;
 write "$fBufrTmp3";
EOF
${tools_dir}/codes_bufr_filter $fRules $fBufrTmp1

cat > $fRules <<EOF
 set unpack=1;
 print "[numberOfSubsets] [stationOrSiteName] [longStationName] [icaoLocationIndicator] [airTemperature]";
EOF
v2=$( ${tools_dir}/codes_bufr_filter $fRules $fBufrTmp2 )
v3=$( ${tools_dir}/codes_bufr_filter $fRules $fBufrTmp3 )
[ "$v2" = "2 A1 A2 B1 B2 C1 C2 280 281" ]
[ "$v3" = "2 A3 A4 B3 B4 C3 C4 282 283" ]

# doSimpleThinning extracts twice
cat > $fRules <<EOF
 set simpleThinningSkip=1;
 set doSimpleThinning=1;
 write;
EOF
${tools_dir}/codes_bufr_filter -o $fBufrTmp2 $fRules $fBufrTmp1

cat > $fRules <<EOF
 set unpack=1;
 print "[numberOfSubsets] [stationOrSiteName] [longStationName] [icaoLocationIndicator] [airTemperature]";
EOF
v2=$( ${tools_dir}/codes_bufr_filter $fRules $fBufrTmp2 )
[ "$v2" = "2 A1 A3 B1 B3 C1 C3 280 282" ]


# Clean up
rm -f ${f}.log ${f}.log.ref
rm -f $fBufrTmp1 $fBufrTmp2 $fBufrTmp3 $fLog $fRules
