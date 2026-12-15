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

# Enter data dir
cd ${data_dir}/bufr

# Define a common label for all the tmp files
label="bufr_ls_test"

fLog=${label}".log"
rm -f $fLog
touch $fLog
fTmp=${label}".tmp.txt"
rm -f $fTmp

#----------------------------------------------
# Test default "ls" on all the bufr data files
#----------------------------------------------
bufr_files=`cat bufr_data_files.txt`
for f in ${bufr_files} ; do
   echo $f >> $fLog
   ${tools_dir}/bufr_ls $f >> $fLog
done

#-----------------
# Test "-p" switch
#-----------------
f="aaen_55.bufr"
ref_ls=$f".ls.ref"
res_ls=$f".ls.test"
REDIRECT=/dev/null

${tools_dir}/bufr_ls -p totalLength,bufrHeaderCentre,bufrHeaderSubCentre,masterTableNumber,masterTablesVersionNumber,localTablesVersionNumber,numberOfSubsets,localNumberOfObservations $f 2> $REDIRECT > $fTmp

# Write the values into a file and compare with ref
awk NR==3 $fTmp | awk '{split($0,a," "); for (i=1; i<=8; i++) print a[i]}' > $res_ls
diff $ref_ls $res_ls

# ------------------------
# Test printing array key
# ------------------------
set +e
${tools_dir}/bufr_ls -p numericValues $f >$fTmp 2>&1
status=$?
set -e
[ $status -ne 0 ]
cat $fTmp
grep -q "Passed array is too small" $fTmp

# Array key as string. Compressed and uncompressed data
for f1 in aaen_55.bufr syno_1.bufr; do
    set +e
    ${tools_dir}/bufr_ls -p numericValues:s $f1 >$fTmp 2>&1
    status=$?
    set -e
    [ $status -ne 0 ]
    cat $fTmp
    grep -q "Passed array is too small" $fTmp
done


# ------------------------
# Test setting header key
# ------------------------
${tools_dir}/bufr_ls -s satelliteID=313 -p satelliteID aaen_55.bufr > $fTmp
grep -q "313" $fTmp


# ------------------------
# Test -w
# ------------------------
${tools_dir}/bufr_ls -w count=2 syno_multi.bufr

# ------------------------
# Test corner cases
# ------------------------
echo BUFR > $fTmp
set +e
${tools_dir}/bufr_ls $fTmp > $fLog 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -w "unreadable message" $fLog

set +e
${tools_dir}/bufr_ls -j $fTmp > $fLog 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -w "unreadable message" $fLog

# Message which ends inside section3Length
printf 'BUFR\000\000\040\004' > $fTmp
printf '\000\000\026\000\000\142\000\000\000\000\000\000\000\037\000\007\344\001\001\000\067\067' >> $fTmp
printf '\067\067' >> $fTmp
${tools_dir}/bufr_ls $fTmp > $fLog 2>&1
grep -w "over message boundary" $fLog
# Failure to decode the data section (more subsets declared than encoded):
# the keys read after the failed unpack must report the error too
tempBufr=temp.$label.bufr
${tools_dir}/bufr_set -s numberOfSubsets=3000 $ECCODES_SAMPLES_PATH/BUFR4.tmpl $tempBufr
set +e
${tools_dir}/bufr_ls -s unpack=1 -p numericValues $tempBufr > $fLog 2>&1
status=$?
set -e
[ $status -ne 0 ]
grep -q "numericValues (Decoding invalid)" $fLog
rm -f $tempBufr


# Clean up
rm -f $fLog $res_ls
rm -f $fTmp
