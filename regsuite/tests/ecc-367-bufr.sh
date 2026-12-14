#!/bin/sh

# DESCRIPTION: ECC-367: BUFR extractSubsets for stationOrSiteName key

# Always source the include script
. ./include

# Point to where the data is to be found and the reference files
my_ID=ECC-367
this_test=$my_ID
my_data=${data_dir}/${this_test}
my_ref=${ref_dir}/${this_test}

temp=$TMPDIR/temp.test.${my_ID}
tempExtractFilt=$TMPDIR/temp.exfilt.${my_ID}
tempPrintFilt=$TMPDIR/temp.prfilt.${my_ID}
input=$my_data/stationOrSiteName_subset_nok.bufr

cat > $tempPrintFilt<<EOF
 set unpack=1;
 print "s=[stationOrSiteName!1]";
EOF

# subset 2
# ---------------------------------------------
cat > $tempExtractFilt<<EOF
 set unpack=1;
 set extractSubsetIntervalStart=2;
 set extractSubsetIntervalEnd=2;
 set doExtractSubsets=1;
 set pack=1;
 write;
EOF
${tools_dir}/bufr_filter -o $temp $tempExtractFilt $input
result=`${tools_dir}/bufr_filter $tempPrintFilt $temp`
[ "$result" = "s=MEULABOH/CUT NYAK" ]

# subset 4
# ---------------------------------------------
cat > $tempExtractFilt<<EOF
 set unpack=1;
 set extractSubsetIntervalStart=4;
 set extractSubsetIntervalEnd=4;
 set doExtractSubsets=1;
 set pack=1;
 write;
EOF
${tools_dir}/bufr_filter -o $temp $tempExtractFilt $input
result=`${tools_dir}/bufr_filter $tempPrintFilt $temp`
[ "$result" = "s=GUNUNG SITOLI/BINAK" ]


# Do all of them
# -----------------------------------------------
cat > $tempExtractFilt<<EOF
 assert(numberOfSubsets == 27);
 set unpack=1;
 set extractSubsetList={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27};
 set doExtractSubsets=1;
 write;
EOF
#cat $tempExtractFilt
${tools_dir}/bufr_filter -o $temp $tempExtractFilt $input
${tools_dir}/bufr_compare $input $temp


# Clean up
rm -f $temp $tempExtractFilt $tempPrintFilt
