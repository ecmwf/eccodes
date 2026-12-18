#!/bin/sh

# DESCRIPTION: ECC-356: ident is not shown in the dump
# REQUIRES: network

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-356
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempDir=$TMPDIR/temp.test.${my_ID}.dir
temp=temp.test.${my_ID}          # inside tempDir
tempRef=temp.test.${my_ID}.ref   # inside tempDir

# Create temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

# Download input BUFR file
FILE=airc_142.bufr
bufr_download $FILE

${tools_dir}/bufr_dump $FILE | grep -A1 'key.*:.*ident' > $temp
cat > $tempRef <<EOF
      "key" : "ident",
      "value" : "UPS238"
EOF
diff $tempRef $temp

# Also check plain dump
${tools_dir}/bufr_dump -p $FILE | grep -q 'ident="UPS238"'


# Clean up
cd
rm -rf "$tempDir"
