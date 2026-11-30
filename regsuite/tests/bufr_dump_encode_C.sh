#!/bin/sh

# DESCRIPTION: bufr_dump encode C
# REQUIRES: network

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=bufr_dump_encode_C
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

label=$my_ID

temp=$TMPDIR/temp.test.${my_ID}
tempDir=$TMPDIR/temp.test.${my_ID}.dir
tempBufr=outfile.bufr

rm -rf "$tempDir"
mkdir -p $tempDir
cd $tempDir

URL="https://sites.ecmwf.int/repository/eccodes/test-data/eccodes_test_data.tar.gz"
wget --tries=1 --timeout=10 -nv -q $URL
tar zxf eccodes_test_data.tar.gz  > /dev/null 2>&1
rm -f eccodes_test_data.tar.gz data/bufr/bad.bufr data/bufr/vos308014_v3_26.bufr

bufr_files=`ls data/bufr/*.bufr`

# Compiler and flags for the ecCodes build tree (see include)
COMPILER=$CC
FLAGS_COMPILER=$ECCODES_CFLAGS
FLAGS_LINKER=$ECCODES_LIBS
COMPILE_AND_RUN=1

for file in ${bufr_files}
do
  base=`basename $file`
  tempSrc=$label.$base.c
  tempExe=$label.$base.exe

  # Generate C code from BUFR file
  ${tools_dir}/bufr_dump -EC $file > $tempSrc

  # ias1_240 is too large for this test
  # uegabe has a non-ECMWF local section
  if [ "$base" = "ias1_240.bufr" -o "$base" = "uegabe.bufr" ]; then
    rm -f $tempSrc
    continue
  fi

  # Compile
  if [ $COMPILE_AND_RUN -eq 1 ]; then
    # Skip very large generated files under ASan (compiler runs out of memory)
    if [ ${ASAN_BUILD:-0} -eq 1 ]; then
        _lines=$(wc -l < $tempSrc)
        if [ $_lines -gt 50000 ]; then
            echo "Skipping $base (too large for ASan: $_lines lines)"
            rm -f $tempSrc
            continue
        fi
    fi
    $COMPILER -o $tempExe $tempSrc $FLAGS_COMPILER $FLAGS_LINKER ${ASAN_COMPILE_FLAGS:-}

    # The executable always creates a file called outfile.bufr
    # valgrind --log-file=vlog.$base.txt  --leak-check=full --error-exitcode=1 ./$tempExe >/dev/null
    ./$tempExe >/dev/null

    ${tools_dir}/bufr_compare $file $tempBufr

    TEMP_OUT1=${label}.$base.dump.out
    TEMP_OUT2=${label}.$tempBufr.dump.out
    ${tools_dir}/bufr_dump -p $file     > $TEMP_OUT1
    ${tools_dir}/bufr_dump -p $tempBufr > $TEMP_OUT2
    diff $TEMP_OUT1 $TEMP_OUT2
    rm -f $TEMP_OUT1 $TEMP_OUT2
  fi

  rm -f $tempExe $tempSrc $tempBufr
done

# Clean up
cd
rm -rf "$tempDir"
