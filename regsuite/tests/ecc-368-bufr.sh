#!/bin/sh

# DESCRIPTION: ECC-368: Last element of BUFR message not found when using search expression

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-368
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

tempOut=$TMPDIR/temp.text.${my_ID}
tempFilt=$TMPDIR/temp.filter.${my_ID}
tempRef=$TMPDIR/temp.ref.${my_ID}

cat > $tempFilt<<EOF
 set unpack=1;
 print "[cloudCoverTotal]";
 print "[/subsetNumber=1/cloudCoverTotal]";
EOF

input=$my_data/airs.bufr
${tools_dir}/bufr_filter $tempFilt $input > $tempOut

cat > $tempRef<<EOF
100
100
EOF

diff $tempRef $tempOut

rm -f $tempOut $tempFilt $tempRef
