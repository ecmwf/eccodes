#!/bin/sh

# DESCRIPTION: ECC-348: BUFR decoding not to fail when wrong data section length

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-348
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}
temp=$TMPDIR/temp.test.${my_ID}


bad_bufr=$my_data/bssh178.subset120.out.nok.bufr

# Plain decode should fail
unset ECCODES_BUFRDC_MODE_ON
set +e
${tools_dir}/bufr_dump $bad_bufr >/dev/null 2>&1
status=$?
set -e
[ $status -ne 0 ]

# Now enable BUFRDC mode and it should pass
export ECCODES_BUFRDC_MODE_ON=1
${tools_dir}/bufr_dump $bad_bufr >/dev/null 2>&1

# Check corrupt value is set to MISSING
cat > $temp <<EOF
 set unpack=1;
 if (missing(qualityInformationAwsData)) {
   print "OK. qualityInformationAwsData is missing as expected";
 } else {
   assert(0);
 }
EOF
${tools_dir}/bufr_filter $temp $bad_bufr >/dev/null 2>&1


rm -f $temp
