#!/bin/sh

# DESCRIPTION: ECC-325: Memory leaks during BUFR unpack
# REQUIRES: valgrind network

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-325
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempDir=$TMPDIR/temp.test.${my_ID}.dir
tempLog=temp.test.${my_ID}.log

# Temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

# Download input BUFR file
IASI_FILE=ias1_240.bufr
bufr_download $IASI_FILE

# Check normal dump does not fail
${tools_dir}/bufr_dump $IASI_FILE >/dev/null

valgrind --leak-check=full --log-file=$tempLog ${tools_dir}/bufr_dump $IASI_FILE >/dev/null

if [ ! -f "$tempLog" ]; then
    echo "Missing $tempLog.  Where is the log file from valgrind?"
    exit 1
fi

# Extract the amount in bytes from summary line of log
expected_leaks=0
amount=`grep 'definitely lost: ' $tempLog | sed -e 's/.*definitely lost: \(.*\) bytes.*/\1/' | tr -d ','`
if [ $amount -gt $expected_leaks ]; then
   echo "Test $my_ID failed. Leaked too many bytes. Was expecting no more than $expected_leaks, got $amount!"
   exit 1
fi

# Clean up
cd
rm -fr $tempDir

