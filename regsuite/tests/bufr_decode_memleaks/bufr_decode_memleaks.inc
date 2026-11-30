#!/bin/sh
# Test body, run in parts by the scripts part*.sh in this directory

# DESCRIPTION: BufrDecodeMemLeaks: Check BUFR decode does not leak
# REQUIRES: valgrind network flock

# Always source the include script
. ./include

# Point to where the data and the reference files are to be found
my_ID=BufrDecodeMemLeaks
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempDir=$TMPDIR/temp.test.${my_ID}.dir
tempFilt=temp.${my_ID}.filt
tempLog=temp.${my_ID}.log

# Create temporary directory
rm -rf "$tempDir"
mkdir $tempDir
cd $tempDir

echo 'Getting the data tarball...'
# The test data tarball (downloaded once, shared with other tests)
regsuite_test_data_tarball

bufr_files=`ls data/bufr/*.bufr | grep -v -e '/bad\.bufr$' -e '/vos308014_v3_26\.bufr$'`
VALGRIND_OPTIONS="--error-exitcode=1 --leak-check=full --log-file=$tempLog"

cat > $tempFilt <<EOF
  set unpack=1;
EOF

echo 'Decode them all with valgrind...'
for bf in $(regsuite_part $bufr_files); do
  valgrind $VALGRIND_OPTIONS ${tools_dir}/codes_bufr_filter $tempFilt $bf >/dev/null
done

# Clean up
cd
rm -rf $tempDir
