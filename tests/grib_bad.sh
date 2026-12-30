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

REDIRECT=/dev/null

# Do not fail on wrong length
${tools_dir}/grib_ls -7 ${data_dir}/bad.grib 2> $REDIRECT > $REDIRECT

# Do fail on wrong length
set +e
${tools_dir}/grib_ls ${data_dir}/bad.grib 2> $REDIRECT > $REDIRECT
status=$?
set -e
[ $status -ne 0 ]

# Coded total length (1 octet) shorter than the header already read:
# the message is rejected and the next one is still decoded
tempGrib=temp.grib_bad.grib
tempOut=temp.grib_bad.out
printf 'GRIB\377\377\000\002\000\000\000\000\000\000\000\001' > $tempGrib
cat $ECCODES_SAMPLES_PATH/GRIB2.tmpl >> $tempGrib
set +e
${tools_dir}/grib_copy $tempGrib $tempOut 2> $REDIRECT > $REDIRECT
status=$?
set -e
[ $status -ne 0 ]
count=`${tools_dir}/grib_count $tempOut`
[ $count -eq 1 ]

# Clean up
rm -f $tempGrib $tempOut
# Section length larger than the message: changing the edition must fail
# ----------------------------------------------------------------------
label="grib_bad_test"
tempGrib=temp.$label.grib
tempOut=temp.$label.out
tempLog=temp.$label.log
input=$ECCODES_SAMPLES_PATH/GRIB1.tmpl
# Section 4 starts at offset 92. Change its length (first 3 octets) from 11 to 104
head -c 92 $input > $tempGrib
printf '\000\000\150' >> $tempGrib
tail -c 12 $input >> $tempGrib
set +e
${tools_dir}/grib_set -s edition=2 $tempGrib $tempOut > $tempLog 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "beyond the end of the message" $tempLog


# Missing field (data_dummy_field) whose grid gives a huge number of points
# (centre 78, grid 192: numberOfPoints = nd*(Ni+1)*(Ni+1))
printf '\107\122\111\102\000\000\124\001\000\000\034\002\116\000\377\200\013\001\000\000\032\013\030\000\000\001\000\000\000\000\000\000\025\000\000\000\000\000\040\000\377\300' > $tempGrib
printf '\000\000\000\000\057\176\052\015\042\055\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\014\000\377\377\000\000\000\000\000\000\067\067\067\067' >> $tempGrib
${tools_dir}/grib_dump $tempGrib > $tempLog 2>&1
grep -Eq "data_dummy_field: Invalid numberOfPoints|Integer overflow" $tempLog


# GRIB2 message with only section 0: the lookup of the next section number
# is beyond the end of the message
printf 'GRIB\000\000\000\002\000\000\000\000\000\000\000\0247777' > $tempGrib
${tools_dir}/grib_ls $tempGrib > $tempLog 2>&1
grep -q "Reading sectionNumber of lookup at offset 20-21 over message boundary" $tempLog


# Simple packing: numberOfValues larger than the data section holds.
# Neither the array nor a single element must be read beyond the data section
cat > $tempOut <<EOF
 set bitsPerValue=8;
 set values={1,2,3,4,5,6,7,8};
 write;
EOF
${tools_dir}/grib_filter -o $tempGrib $tempOut $ECCODES_SAMPLES_PATH/GRIB2.tmpl
${tools_dir}/grib_set -s numberOfValues=496 $tempGrib $tempOut
${tools_dir}/grib_ls -i 300 $tempOut > $tempLog 2>&1
grep -q "Data section size mismatch" $tempLog
set +e
${tools_dir}/grib_get -p max $tempOut > $tempLog 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "Data section size mismatch" $tempLog

rm -f $tempGrib $tempOut $tempLog

# GRIB2 message without Section 1 and with a local grid definition template (32768).
# The template file name "grib2/local/[centreForLocal]/template.3.32768.def" cannot be
# recomposed because the key centreForLocal does not exist. This must be reported as
# an error and must not abort
tempGrib=temp.grib_bad.nosec1.grib
tempText=temp.grib_bad.nosec1.txt
printf 'GRIB\000\000\000\002\000\000\000\000\000\000\000\042' > $tempGrib
printf '\000\000\000\016\003\000\000\000\000\001\000\000\200\000' >> $tempGrib
printf '7777' >> $tempGrib
${tools_dir}/grib_ls -M $tempGrib > $REDIRECT 2> $tempText
grep -q "Unable to find template gridDefinitionSection" $tempText
rm -f $tempGrib $tempText

# GRIB2 message without Section 1: the MTG2Switch concepts cannot build the names of
# their files. This must not break the parsing of definition files for later messages
tempGrib=temp.grib_bad.mtg2.grib
tempText=temp.grib_bad.mtg2.txt
printf 'GRIB\000\000\000\002\000\000\000\000\000\000\000\042' > $tempGrib
printf '\000\000\000\011\004\000\000\000\000' >> $tempGrib
printf '\000\000\000\005\007' >> $tempGrib
printf '7777' >> $tempGrib
set +e
${tools_dir}/grib_ls -j -p centre,MTG2Switch $tempGrib $ECCODES_SAMPLES_PATH/GRIB2.tmpl > $tempText 2>&1
set -e
grep -q '"centre": "ecmf"' $tempText
rm -f $tempGrib $tempText
