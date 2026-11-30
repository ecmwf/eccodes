#!/bin/sh

# DESCRIPTION: bufr_dump decode Python
# REQUIRES: python network

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=bufr_dump_decode_python
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

label=$my_ID

temp=$TMPDIR/temp.test.${my_ID}
tempDir=$TMPDIR/temp.test.${my_ID}.dir


export ECCODES_DIR=$WORK

print_python3_info

rm -rf "$tempDir"
mkdir -p $tempDir
cd $tempDir

URL="https://sites.ecmwf.int/repository/eccodes/test-data/eccodes_test_data.tar.gz"
wget --tries=1 --timeout=10 -nv -q $URL
tar zxf eccodes_test_data.tar.gz  > /dev/null 2>&1
rm -f eccodes_test_data.tar.gz data/bufr/bad.bufr data/bufr/vos308014_v3_26.bufr

bufr_files=`ls data/bufr/*.bufr`

for file in ${bufr_files}
do
  inputBufr=$file
  base=`basename $file`
  tempSrc=$label.$base.py

  # Too large for this test
  if [ "$base" = "ias1_240.bufr" ]; then
    continue
  fi

  # Generate Python code from BUFR file
  ${tools_dir}/bufr_dump -Dpython $inputBufr > $tempSrc

  $PYTHON_EXEC $tempSrc $inputBufr >/dev/null

  rm -f $tempSrc
done

cd 
rm -fr $tempDir
