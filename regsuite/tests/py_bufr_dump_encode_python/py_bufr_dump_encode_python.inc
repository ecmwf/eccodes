#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: bufr_dump encode Python
# REQUIRES: python network isort flock

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=bufr_dump_encode_python
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

label=$my_ID

temp=$TMPDIR/temp.test.${my_ID}
tempDir=$TMPDIR/temp.test.${my_ID}.dir
tempBufr=outfile.bufr

export ECCODES_DIR=$WORK
print_python3_info


rm -rf "$tempDir"
mkdir -p $tempDir
cd $tempDir

# The test data tarball (downloaded once, shared with other tests)
regsuite_test_data_tarball

bufr_files=`ls data/bufr/*.bufr | grep -v -e '/bad\.bufr$' -e '/vos308014_v3_26\.bufr$'`

for file in $(regsuite_part ${bufr_files})
do
  inputBufr=$file
  base=`basename $file`
  tempSrc=$label.$base.py

  # ias1_240 is too large for this test
  # uegabe has a non-ECMWF local section
  if [ "$base" = "ias1_240.bufr" -o "$base" = "uegabe.bufr" ]; then
    continue
  fi

  # Generate Python code from BUFR file
  ${tools_dir}/bufr_dump -Epython $inputBufr > $tempSrc

  # The python code always creates an output file called outfile.bufr
  $PYTHON_EXEC $tempSrc > /dev/null

  # Check original BUFR file against one we generated from sample
  ${tools_dir}/bufr_compare $inputBufr $tempBufr

  TEMP_OUT1=${label}.$base.dump.out
  TEMP_OUT2=${label}.$tempBufr.dump.out
  ${tools_dir}/bufr_dump -p $inputBufr > $TEMP_OUT1
  ${tools_dir}/bufr_dump -p $tempBufr  > $TEMP_OUT2
  diff $TEMP_OUT1 $TEMP_OUT2
  rm -f $TEMP_OUT1 $TEMP_OUT2

  isort --check $tempSrc

  rm -f $tempSrc $tempBufr
done

cd
rm -rf "$tempDir"
