#!/bin/sh

# DESCRIPTION: python/example py_bufr_encode_flight
# REQUIRES: python

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=py_bufr_encode_flight
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}


export ECCODES_DIR=$WORK

print_python3_info

data_dir="${data_dir}/py_examples/data"

#-----------------------------------------------------
# Create a BUFR from flight data
#----------------------------------------------------
label="bufr_encode_flight_p"

bufr_in=${data_dir}/bufr/syno_1.bufr
csv_in="flight_data.csv"

tempBufr=$TMPDIR/${label}.tmp.bufr
tempOut=$TMPDIR/${label}.tmp.txt

$PYTHON_EXEC py_bufr_encode_flight.py $csv_in $bufr_in $tempBufr

# Make sure output is OK
${tools_dir}/bufr_dump -p $tempBufr > $tempOut
diff $my_ref/ref.dump.txt $tempOut

numSubsets=`${tools_dir}/bufr_get -p numberOfSubsets $tempBufr`
[ "$numSubsets" = "185" ]

rm -f $tempBufr $tempOut
