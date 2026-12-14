#!/bin/sh

# DESCRIPTION: ECC-603: Decode BUFR edition 2

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-603
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempDir=$TMPDIR/temp.test.${my_ID}.dir
tempOut=temp.test.${my_ID}.txt

# Temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

# mars << EOF  1>/dev/null
#  retrieve,
#   class=od,
#   date=1994-01-01,
#   expver=1,
#   obsgroup=ers,
#   obstype=123,
#   stream=oper,
#   time=00:00:00,
#   range=30,
#   type=ob,
#   target="ers.bufr"
# EOF

infile=$my_data/ers.bufr
${tools_dir}/bufr_dump -p $infile > $tempOut

ref=$my_ref/ers.plain.dump
diff $ref $tempOut


# Clean up
cd
rm -fr $tempDir
