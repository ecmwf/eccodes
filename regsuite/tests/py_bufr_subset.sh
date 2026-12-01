#!/bin/sh

# DESCRIPTION: python/example py_bufr_subset
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_subset
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

export ECCODES_DIR=$WORK
$PYTHON_EXEC --version

data_dir="${data_dir}/py_examples/data"


label="bufr_subset_test_p"
fTmp=$TMPDIR/temp.${label}.tmp.txt
rm -f $fTmp

# Prepare ref file
fRef=$TMPDIR/temp.${label}.ref
cat > $fRef<<EOF
message: 0
 numberOfSubsets: 12
/subsetNumber=1/blockNumber
  /subsetNumber=1/blockNumber= 1
  /subsetNumber=1/stationNumber: 27
/subsetNumber=2/blockNumber
  /subsetNumber=2/blockNumber= 1
  /subsetNumber=2/stationNumber: 84
/subsetNumber=3/blockNumber
  /subsetNumber=3/blockNumber= 1
  /subsetNumber=3/stationNumber: 270
/subsetNumber=4/blockNumber
  /subsetNumber=4/blockNumber= 1
  /subsetNumber=4/stationNumber: 272
/subsetNumber=5/blockNumber
  /subsetNumber=5/blockNumber= 1
  /subsetNumber=5/stationNumber: 308
/subsetNumber=6/blockNumber
  /subsetNumber=6/blockNumber= 1
  /subsetNumber=6/stationNumber: 371
/subsetNumber=7/blockNumber
  /subsetNumber=7/blockNumber= 1
  /subsetNumber=7/stationNumber: 381
/subsetNumber=8/blockNumber
  /subsetNumber=8/blockNumber= 1
  /subsetNumber=8/stationNumber: 382
/subsetNumber=9/blockNumber
  /subsetNumber=9/blockNumber= 1
  /subsetNumber=9/stationNumber: 387
/subsetNumber=10/blockNumber
  /subsetNumber=10/blockNumber= 1
  /subsetNumber=10/stationNumber: 413
/subsetNumber=11/blockNumber
  /subsetNumber=11/blockNumber= 1
  /subsetNumber=11/stationNumber: 464
/subsetNumber=12/blockNumber
  /subsetNumber=12/blockNumber= 1
  /subsetNumber=12/stationNumber: 485
EOF

#We check "synop_multi_subset.bufr". The path is
#hardcoded in the example

REDIRECT=/dev/stdout
$PYTHON_EXEC py_bufr_subset.py 2> $REDIRECT > $fTmp

diff $fTmp $fRef

#Clean up
rm -f $fTmp $fRef
