#!/bin/sh

# DESCRIPTION: bufr_dump encode Fortran
# REQUIRES: network fortran

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=bufr_dump_encode_fortran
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
tar zxf eccodes_test_data.tar.gz > /dev/null 2>&1
rm -f eccodes_test_data.tar.gz data/bufr/bad.bufr data/bufr/vos308014_v3_26.bufr

bufr_files=`ls data/bufr/*.bufr`

# Compiler and flags for the ecCodes build tree (see include)
COMPILER=$FC
FLAGS_COMPILER=$ECCODES_FFLAGS
FLAGS_LINKER=$ECCODES_FLIBS
COMPILE_AND_RUN=1

for file in ${bufr_files}
do
  base=`basename $file`
  tempSrc=$label.$base.f90
  tempExe=$label.$base.exe

  # Generate F90 code from BUFR file
  ${tools_dir}/bufr_dump -Efortran $file > $tempSrc

  # ias1_240 is too large for this test
  # uegabe has a non-ECMWF local section
  if [ "$base" = "ias1_240.bufr" -o "$base" = "uegabe.bufr" ]; then
    rm -f $tempSrc
    continue
  fi

  # Compile
  if [ $COMPILE_AND_RUN -eq 1 ]; then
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
